// Dialog Surfer: sees Archicad's own dialogs from inside and, only when armed, fills and closes them.
// Unarmed it is read-only: it records every modal dialog and touches nothing.
//   %TEMP%\DialogSurfer.log          readable log, one line per item
//   %TEMP%\DialogSurfer.dialogs.jsonl one JSON line per dialog seen (for tools: census, recipes)
//
// Two ways to arm it:
//   1. JSON commands, namespace "DialogSurfer", through API.ExecuteAddOnCommand on Archicad's JSON port
//      (Python, Tapir scripts, the official MCP server, any MCP server):
//      RunDialogCommand, Arm, GetLastResult, ReadOpenWindows, GetVersion.
//   2. The arm file %TEMP%\DialogSurfer.arm (UTF-8), one shot, deleted before use:
//        title=New 3D Document     exact dialog title; nothing happens for any other dialog
//                                  ("*" = any dialog, allowed only with press=cancel and no fields)
//        set 4=FDOC-T1             text of a top-level item
//        set 20452/18=...          text of item 18 on the panel (tab page) with id 20452, as the log shows it
//        long 20452/18=1           integer value (check box, pop-up, radio, picker index)
//        real 20450/7=3.0          number value (length, angle ... edits, in Archicad's internal units)
//        press=accept              accept | cancel | none | <button text> (button text: Windows dialogs and prompts)
//
// Real input (JSON only): a field may click, check, type, pick a list row or a pop-up entry through the control's own
// window, so the dialog reacts as it does to a person. Clicks are posted; each dialog has a Run that waits while a
// nested dialog is open. If any field fails, the dialog is cancelled, never confirmed half-filled.
//
// Switches: %TEMP%\\DialogSurfer.nohook (at start: no settings hook), %TEMP%\\DialogSurfer.deep (log more per item).
//
// Dialogs that are not Archicad (DG) dialogs, such as prompts ("Save changes?") and Windows file dialogs, are found
// as windows of Archicad's main thread; their fields are addressed by control id.
#include "APIEnvir.h"
#include "ACAPinc.h"

#include "DG.h"
#include "DGModule.hpp"
#include "DGDialog.hpp"
#include "DGItem.hpp"
#include "DGApplication.hpp"
#include "DGApplicationObserver.hpp"
#include "DGCommandDescriptor.hpp"
#if defined (WINDOWS)
#include "DGWin.h"
#endif
#include "DGTabControl.hpp"
#include "DGTabPage.hpp"
#include "UC.h"
#include "UCRollDown.hpp"
#include "UCPopup.hpp"
#include "ObjectStateJSONConversion.hpp"
#include "DGListBox.hpp"
#include "DGTreeView.hpp"
#include "DGPopUp.hpp"

#include "SettingsHook.hpp"

#include <cstdio>
#include <cstring>
#include <map>
#include <chrono>
#include <ctime>
#if defined (WINDOWS)
#include <share.h>
#else
#include <cstdlib>
#include <cxxabi.h>
#include <dispatch/dispatch.h>
#endif
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <typeinfo>
#include <cstring>
#include <string>
#include <vector>
#include <deque>
#include <list>

static const char* kVersion   = "0.4.0";
static const char* kNamespace = "DialogSurfer";

// --- Small helpers ----------------------------------------------------------------------------------------------------

static std::string U8 (const GS::UniString& s) { return std::string (s.ToCStr (CC_UTF8).Get ()); }

static std::string JsonStr (const std::string& s)
{
	std::string out = "\"";
	for (unsigned char c : s) {
		switch (c) {
			case '"':  out += "\\\""; break;
			case '\\': out += "\\\\"; break;
			case '\n': out += "\\n";  break;
			case '\r': out += "\\r";  break;
			case '\t': out += "\\t";  break;
			default:
				if (c < 0x20) { char b[8]; snprintf (b, sizeof (b), "\\u%04x", c); out += b; }
				else out += (char) c;
		}
	}
	return out + "\"";
}

// --- Platform layer (Windows / macOS) -----------------------------------------------------------------------------

static unsigned long long NowMs ()
{
	return (unsigned long long) std::chrono::duration_cast<std::chrono::milliseconds> (std::chrono::steady_clock::now ().time_since_epoch ()).count ();
}

#if defined (WINDOWS)
typedef std::wstring PathStr;
static PathStr TempPath (const char* name)
{
	wchar_t path[MAX_PATH];
	GetTempPathW (MAX_PATH, path);
	return PathStr (path) + GS::UniString (name).ToUStr ().Get ();
}
static FILE* OpenShared (const PathStr& p, const char* mode)   // readable by others while Archicad runs
{
	return _wfsopen (p.c_str (), GS::UniString (mode).ToUStr ().Get (), _SH_DENYNO);
}
static void RemoveFile (const PathStr& p) { _wremove (p.c_str ()); }
static GS::UniString PathToUni (const PathStr& p) { return GS::UniString (p.c_str ()); }
#else
typedef std::string PathStr;
static PathStr TempPath (const char* name)
{
	const char* dir = getenv ("TMPDIR");
	PathStr base = dir != nullptr ? dir : "/tmp/";
	if (!base.empty () && base.back () != '/') base += '/';
	return base + name;
}
static FILE* OpenShared (const PathStr& p, const char* mode) { return fopen (p.c_str (), mode); }
static void RemoveFile (const PathStr& p) { remove (p.c_str ()); }
static GS::UniString PathToUni (const PathStr& p) { return GS::UniString (p.c_str (), CC_UTF8); }
#endif

static std::string ClassName (const std::type_info& t)
{
#if defined (WINDOWS)
	std::string n = t.name ();
	return n.rfind ("class ", 0) == 0 ? n.substr (6) : n;
#else
	int status = 0;
	char* d = abi::__cxa_demangle (t.name (), nullptr, nullptr, &status);
	std::string n = (status == 0 && d != nullptr) ? d : t.name ();
	free (d);
	return n;
#endif
}

// --- Log ----------------------------------------------------------------------------------------------------------------

static FILE* gLog  = nullptr;
static FILE* gJson = nullptr;

static void Log (const char* text)
{
	if (gLog == nullptr) return;
	const auto now = std::chrono::system_clock::now ();
	const std::time_t secs = std::chrono::system_clock::to_time_t (now);
	const int ms = (int) (std::chrono::duration_cast<std::chrono::milliseconds> (now.time_since_epoch ()).count () % 1000);
	std::tm t {};
#if defined (WINDOWS)
	localtime_s (&t, &secs);
#else
	localtime_r (&secs, &t);
#endif
	fprintf (gLog, "%02d:%02d:%02d.%03d  %s\n", t.tm_hour, t.tm_min, t.tm_sec, ms, text);
	fflush (gLog);
}

static void Log (const std::string& text)   { Log (text.c_str ()); }

static void JsonLine (const std::string& line)
{
	if (gJson == nullptr) return;
	fprintf (gJson, "%s\n", line.c_str ());
	fflush (gJson);
}

// --- Reading a dialog: one record per item ----------------------------------------------------------------------------

struct ItemRec {
	short       panel = 0;            // the panel (dialog or tab page) the item sits on
	short       item  = 0;
	int         depth = 0;            // 0 = the dialog itself, 1 = a tab page, ...
	std::string cls;
	std::string text;
	bool        hasVal  = false;
	long        val     = 0;
	bool        visible = true;
	int         expanded = -1;         // RollDown: 1 open, 0 folded, -1 not a RollDown
	std::string picker;               // UC257 picker type: pen, fill, surface, ...
	std::string label;                // nearest text label to the left (or above)
	std::vector<std::string> rows;    // list or tree rows
	short       left = 0, top = 0, right = 0, bottom = 0;
	short       page = 0;             // for a TabControl: the panel id of each page follows as its own records
	short       type = 0;             // DG_ITM_... (deep log only, like the next three)
	std::string win;                  // class of the control's window
	std::string desc;                 // accessibility description
	std::string tip;                  // tooltip: the only name an icon button has
};

static bool IsTextClass (const std::string& cls)
{
	return (cls.find ("LeftText") != std::string::npos || cls.find ("RightText") != std::string::npos ||
	        cls.find ("CenterText") != std::string::npos || cls.find ("GroupBox") != std::string::npos);
}

static bool ValueKind (const std::string& cls)
{
	return cls.find ("Check") != std::string::npos || cls.find ("Radio") != std::string::npos ||
	       cls.find ("PopUp") != std::string::npos || cls.find ("IntEdit") != std::string::npos ||
	       cls.find ("Slider") != std::string::npos || cls.find ("UC257") != std::string::npos;
}

static const char* PickerName (UShort type)
{
	switch (type) {
		case T257_PEN:         return "pen";
		case T257_FILL:        return "fill";
		case T257_CFILL:       return "compositeFill";
		case T257_MATERIAL:    return "surface";
		case T257_TEXT:        return "textList";
		case T257_ICONTEXT:    return "iconTextList";
		case T257_MENU:        return "menu";
		case T257_ZONECAT:     return "zoneCategory";
		case T257_LAYER:       return "layer";
		case T257_PROFILE:     return "profile";
		case T257_BUILDINGMAT: return "buildingMaterial";
		default:               return "unknown";
	}
}

static bool gDeep = false;            // %TEMP%\DialogSurfer.deep exists: record more per item

static bool FileExists (const PathStr& p)
{
	FILE* f = OpenShared (p, "rb");
	if (f != nullptr) fclose (f);
	return f != nullptr;
}

static std::string WindowClassOf (short panelId, short itemId);  // "" on macOS

static bool IsNode (Int32 node) { return node != DG_TVI_NONE && node != DG_TVI_ROOT; }

static void ReadRows (short panelId, short itemId, const std::string& cls, ItemRec& r)
{
	const size_t kMaxRows = 300;
	if (cls.find ("ListBox") != std::string::npos) {
		const short n = DGListGetItemCount (panelId, itemId);
		for (short i = 1; i <= n && r.rows.size () < kMaxRows; ++i) {
			std::string row = U8 (DGListGetItemText (panelId, itemId, i));
			if (row.empty ()) row = U8 (DGListGetTabItemText (panelId, itemId, i, 1));
			r.rows.push_back (row);
		}
	} else if (cls.find ("TreeView") != std::string::npos) {
		// Depth-first, with the depth as leading dots.
		struct Frame { Int32 node; int depth; };
		std::vector<Frame> stack;
		Int32 first = DGTreeViewGetItem (panelId, itemId, DG_TVI_ROOT, DG_TVG_CHILD);
		if (IsNode (first)) stack.push_back ({ first, 0 });
		while (!stack.empty () && r.rows.size () < kMaxRows) {
			Frame f = stack.back ();
			stack.pop_back ();
			r.rows.push_back (std::string (f.depth, '.') + U8 (DGTreeViewGetItemText (panelId, itemId, f.node)));
			Int32 next  = DGTreeViewGetItem (panelId, itemId, f.node, DG_TVG_NEXT);
			Int32 child = DGTreeViewGetItem (panelId, itemId, f.node, DG_TVG_CHILD);
			if (IsNode (next))  stack.push_back ({ next, f.depth });
			if (IsNode (child)) stack.push_back ({ child, f.depth + 1 });
		}
	} else if (cls.find ("ListView") != std::string::npos) {
		const short n = DGListViewGetItemCount (panelId, itemId);
		for (short i = 1; i <= n && r.rows.size () < kMaxRows; ++i) r.rows.push_back (U8 (DGListViewGetItemText (panelId, itemId, i)));
	} else if (cls.find ("UC::Pop") != std::string::npos) {
		const int n = (int) UCPopupGetItemCount (panelId, itemId);
		for (int i = 1; i <= n && r.rows.size () < kMaxRows; ++i) r.rows.push_back (U8 (UCPopupGetItemText (panelId, itemId, (UIndex) i)));
	} else if (cls.find ("PopUp") != std::string::npos && DGGetDialogItemType (panelId, itemId) == DG_ITM_POPUPCONTROL) {
		const short n = DGPopUpGetItemCount (panelId, itemId);
		for (short i = 1; i <= n && r.rows.size () < kMaxRows; ++i) r.rows.push_back (U8 (DGPopUpGetItemText (panelId, itemId, i)));
	}
}

// Pairs every non-text item with the nearest text item on its row to the left, else the closest one above it.
static void PairLabels (std::vector<ItemRec>& recs, size_t from)
{
	for (size_t i = from; i < recs.size (); ++i) {
		ItemRec& r = recs[i];
		if (IsTextClass (r.cls) || r.depth != recs[from].depth || r.panel != recs[from].panel) continue;
		int best = -1, bestDist = 1 << 30;
		for (size_t j = from; j < recs.size (); ++j) {
			const ItemRec& t = recs[j];
			if (t.panel != r.panel || !IsTextClass (t.cls) || t.text.empty () || !t.visible) continue;
			const int midT = (t.top + t.bottom) / 2;
			int dist = 1 << 30;
			if (midT >= r.top - 2 && midT <= r.bottom + 2 && t.right <= r.left + 6)        // same row, to the left
				dist = r.left - t.right;
			else if (t.bottom <= r.top + 2 && r.top - t.bottom < 28 && t.left <= r.right && t.right >= r.left)  // just above
				dist = 1000 + (r.top - t.bottom);
			if (dist < bestDist) { bestDist = dist; best = (int) j; }
		}
		if (best >= 0) r.label = recs[best].text;
	}
}

// Some items have no DG::Item: Archicad reaches them with the C functions only (the name in New Model View Option, the
// list of 3D Styles; seen live). They get a class name from their type.
static const char* RawClass (short type)
{
	switch (type) {
		case DG_ITM_BUTTON:       return "raw:Button";
		case DG_ITM_CHECKBOX:     return "raw:CheckBox";
		case DG_ITM_RADIOBUTTON:  return "raw:RadioButton";
		case DG_ITM_LISTBOX:      return "raw:ListBox";
		case DG_ITM_POPUPCONTROL: return "raw:PopUp";
		case DG_ITM_TABCONTROL:   return "raw:TabControl";
		case DG_ITM_SPINCONTROL:  return "raw:Spin";
		case DG_ITM_SLIDER:       return "raw:Slider";
		case DG_ITM_EDITTEXT:     return "raw:Edit";
		case DG_ITM_STATICTEXT:   return "raw:LeftText";
		case DG_ITM_GROUPBOX:     return "raw:GroupBox";
		case DG_ITM_SEPARATOR:    return "raw:Separator";
		case DG_ITM_ICONITEM:     return "raw:IconItem";
		case DG_ITM_USERITEM:     return "raw:UserItem";
		case DG_ITM_USERCONTROL:  return "raw:UserControl";
		case DG_ITM_TREEVIEW:     return "raw:TreeView";
		case DG_ITM_LISTVIEW:     return "raw:ListView";
		default:                  return "raw:Item";
	}
}

static void WalkPanelId (short panelId, const DG::Panel* panel, int depth, std::vector<ItemRec>& recs)    // panel may be null
{
	const short items   = panel != nullptr ? panel->GetItemCount () : (short) 0;
	const size_t from   = recs.size ();
	std::vector<std::pair<DG::TabControl*, size_t>> tabs;     // the tab control may be null: no DG::Item
	std::map<short, DG::Item*> all;                           // by item id; null: no DG::Item
	for (short i = 0; i < items; ++i) if (DG::Item* item = panel->GetItem (i)) all[item->GetId ()] = item;
	const short count = DGGetDialogItemCount (panelId);
	for (short id = 1; id <= count; ++id) if (all.count (id) == 0 && DGGetDialogItemType (panelId, id) > 0) all[id] = nullptr;
	for (const auto& entry : all) {
		DG::Item* item = entry.second;
		ItemRec r;
		r.panel   = panelId;
		r.item    = entry.first;
		r.depth   = depth;
		r.cls     = item != nullptr ? ClassName (typeid (*item)) : std::string (RawClass (DGGetDialogItemType (panelId, r.item)));
		r.text    = U8 (DGGetItemText (panelId, r.item));
		r.visible = DGIsItemVisible (panelId, r.item) != 0;
		{
			short l = 0, t = 0, rt = 0, b = 0;
			DGGetItemRect (panelId, r.item, &l, &t, &rt, &b);
			r.left = l; r.top = t; r.right = rt; r.bottom = b;
		}
		if (r.cls.find ("UC257") != std::string::npos) r.picker = PickerName (UC257GetType (panelId, r.item));
		if (ValueKind (r.cls)) { r.hasVal = true; r.val = (long) DGGetItemValLong (panelId, r.item); }
		if (UC::RollDown* rd = dynamic_cast<UC::RollDown*> (item)) r.expanded = rd->IsExpanded () ? 1 : 0;
		if (UC::Popup* pp = dynamic_cast<UC::Popup*> (item)) {
			r.hasVal = true;
			r.val = (long) pp->GetSelectedItem ();
			if (r.text.empty () && pp->GetSelectedItem () > 0) r.text = U8 (pp->GetItemText (pp->GetSelectedItem ()));
		}
		ReadRows (panelId, r.item, r.cls, r);
		if (gDeep) {
			r.type = DGGetDialogItemType (panelId, r.item);
			r.win  = WindowClassOf (panelId, r.item);
			r.desc = U8 (DGGetItemDescription (panelId, r.item));
			if (r.type == DG_ITM_BUTTON || r.type == DG_ITM_CHECKBOX || r.type == DG_ITM_RADIOBUTTON) r.tip = U8 (DGGetItemTooltipString (panelId, r.item));
			if (r.rows.empty () && r.type == DG_ITM_LISTBOX)  ReadRows (panelId, r.item, "ListBox", r);    // a list under another class name
			if (r.rows.empty () && r.type == DG_ITM_TREEVIEW) ReadRows (panelId, r.item, "TreeView", r);
		}
		recs.push_back (r);
		DG::TabControl* tab = dynamic_cast<DG::TabControl*> (item);
		if (tab != nullptr || (item == nullptr && DGGetDialogItemType (panelId, r.item) == DG_ITM_TABCONTROL)) tabs.push_back ({ tab, recs.size () - 1 });
	}
	PairLabels (recs, from);
	if (depth >= 6) return;
	for (auto& tp : tabs) {
		const short tabItem = recs[tp.second].item;
		for (short t = 1; t <= DGTabControlGetItemCount (panelId, tabItem); ++t) {
			const DG::TabPage* page = tp.first != nullptr ? tp.first->GetTabPage (t) : nullptr;
			const short pageId = page != nullptr ? page->GetId () : DGTabControlGetTabPageId (panelId, tabItem, t);
			if (pageId == 0 || pageId == panelId) continue;
			recs[tp.second].page = pageId;
			WalkPanelId (pageId, page, depth + 1, recs);
		}
	}
}

static void WalkPanel (const DG::Panel& panel, int depth, std::vector<ItemRec>& recs) { WalkPanelId (panel.GetId (), &panel, depth, recs); }

static std::string RecsToJson (const std::vector<ItemRec>& recs)
{
	std::string out = "[";
	bool firstRec = true;
	for (const ItemRec& r : recs) {
		char buf[256];
		snprintf (buf, sizeof (buf), "{\"panel\":%d,\"item\":%d,\"depth\":%d,\"class\":", r.panel, r.item, r.depth);
		out += (firstRec ? "" : ",") + std::string (buf) + JsonStr (r.cls) + ",\"text\":" + JsonStr (r.text);
		firstRec = false;
		if (!r.label.empty ())  out += ",\"label\":" + JsonStr (r.label);
		if (r.hasVal)           out += ",\"val\":" + std::to_string (r.val);
		if (!r.visible)         out += ",\"visible\":false";
		if (r.expanded >= 0)    out += std::string (",\"expanded\":") + (r.expanded ? "true" : "false");
		if (!r.picker.empty ()) out += ",\"picker\":" + JsonStr (r.picker);
		if (r.page != 0)        out += ",\"page\":" + std::to_string (r.page);
		if (r.type != 0)        out += ",\"type\":" + std::to_string (r.type);
		if (!r.win.empty ())    out += ",\"win\":" + JsonStr (r.win);
		if (!r.desc.empty ())   out += ",\"desc\":" + JsonStr (r.desc);
		if (!r.tip.empty ())    out += ",\"tip\":" + JsonStr (r.tip);
		snprintf (buf, sizeof (buf), ",\"rect\":[%d,%d,%d,%d]", r.left, r.top, r.right, r.bottom);
		out += buf;
		if (!r.rows.empty ()) {
			out += ",\"rows\":[";
			for (size_t k = 0; k < r.rows.size (); ++k) out += (k ? "," : "") + JsonStr (r.rows[k]);
			out += "]";
		}
		out += "}";
	}
	return out + "]";
}

static void LogRecs (const std::vector<ItemRec>& recs)
{
	char buf[512];
	for (const ItemRec& r : recs) {
		std::string extra;
		if (r.hasVal)           extra += " val=" + std::to_string (r.val);
		if (!r.picker.empty ()) extra += " picker=" + r.picker;
		if (r.expanded >= 0)    extra += r.expanded ? " [open]" : " [folded]";
		if (!r.visible)         extra += " [hidden]";
		if (!r.label.empty ())  extra += " label=\"" + r.label + "\"";
		if (r.type != 0)        extra += " type=" + std::to_string (r.type);
		if (!r.win.empty ())    extra += " win=" + r.win;
		if (!r.desc.empty ())   extra += " desc=\"" + r.desc + "\"";
		if (!r.tip.empty ())    extra += " tip=\"" + r.tip + "\"";
		snprintf (buf, sizeof (buf), "%*s %5d/%-3d  %-28s", 4 + 2 * r.depth, "", r.panel, r.item, r.cls.c_str ());
		Log (std::string (buf) + extra + " text=" + r.text);
		for (const std::string& row : r.rows) Log (std::string (8 + 2 * r.depth, ' ') + "  | " + row);
		if (r.page != 0) {
			snprintf (buf, sizeof (buf), "%*s page: panel %d", 6 + 2 * r.depth, "", r.page);
			Log (buf);
		}
	}
}

// --- Windows (non-DG) dialogs: prompts, file dialogs ------------------------------------------------------------------
#if defined (WINDOWS)

struct WinRec { HWND hwnd; std::string cls; std::string title; };

static std::string WinText (HWND h)
{
	wchar_t buf[512] = {};
	DWORD_PTR got = 0;                    // file dialogs have controls on other threads: never wait for a hung one
	SendMessageTimeoutW (h, WM_GETTEXT, 511, (LPARAM) buf, SMTO_ABORTIFHUNG, 200, &got);
	buf[511] = 0;
	return U8 (GS::UniString (buf));
}

static std::string WinClass (HWND h)
{
	wchar_t buf[128];
	GetClassNameW (h, buf, 128);
	return U8 (GS::UniString (buf));
}

static BOOL CALLBACK CollectThreadWindow (HWND h, LPARAM lp)
{
	auto* out = reinterpret_cast<std::vector<WinRec>*> (lp);
	if (!IsWindowVisible (h) || !IsWindowEnabled (h) || GetWindow (h, GW_OWNER) == nullptr) return TRUE;
	const std::string cls = WinClass (h);
	const short id = DGGetDialogWindowId (h);
	// A prompt is a DG alert (not in the modal dialog list) or a plain Windows dialog. Not a palette, and not another
	// add-on's floating window: those must never be closed.
	// Also MODAL: Windows file dialogs get a DG id and this type, and Archicad's older dialogs (Go to Story, Floor Plan
	// Scale) are made without a DG::ModalDialog. Neither is in the modal dialog list (seen live);
	// NonDGDialogs leaves out the ones that are.
	if (id != 0 ? (DGGetDialogType (id) & (DG_DT_ALERT | DG_DT_MODAL)) == 0 : cls != "#32770") return TRUE;
	out->push_back ({ h, cls, WinText (h) });
	return TRUE;
}

// The enabled, owned, visible windows of Archicad's main thread that are not DG dialogs: prompts and file dialogs.
static std::vector<WinRec> NonDGDialogs ()
{
	std::vector<WinRec> out;
	EnumThreadWindows (GetCurrentThreadId (), CollectThreadWindow, reinterpret_cast<LPARAM> (&out));
	for (DG::ModalDialog* d = DG::GetFirstModalDialog (); d != nullptr; d = d->GetNextModalDialog ()) {
		const HWND listed = reinterpret_cast<HWND> (DGGetDialogWindow (d->GetId ()));
		out.erase (std::remove_if (out.begin (), out.end (), [&] (const WinRec& w) { return w.hwnd == listed; }), out.end ());
	}
	return out;
}

static BOOL CALLBACK LogThreadWindow (HWND h, LPARAM)
{
	if (!IsWindowVisible (h) || !IsWindowEnabled (h) || GetWindow (h, GW_OWNER) == nullptr) return TRUE;
	const short id = DGGetDialogWindowId (h);
	Log ("      window class=" + WinClass (h) + " dg=" + std::to_string (id) + " type=" + std::to_string (id != 0 ? DGGetDialogType (id) : 0) + " text=" + WinText (h));
	return TRUE;
}

static const WinRec& FrontWindow (const std::vector<WinRec>& wins)      // wins is not empty; enumerated front to back
{
	const HWND active = GetActiveWindow ();
	for (const WinRec& w : wins) if (w.hwnd == active) return w;
	return wins.front ();
}

struct ChildRec { HWND hwnd; int id; std::string cls; std::string text; };

static BOOL CALLBACK CollectChild (HWND h, LPARAM lp)
{
	auto* out = reinterpret_cast<std::vector<ChildRec>*> (lp);
	out->push_back ({ h, GetDlgCtrlID (h), WinClass (h), WinText (h) });
	return TRUE;
}

static std::vector<ChildRec> Children (HWND h)
{
	std::vector<ChildRec> out;
	EnumChildWindows (h, CollectChild, reinterpret_cast<LPARAM> (&out));
	return out;
}

static std::string StripAmp (std::string s)
{
	std::string out;
	for (char c : s) if (c != '&') out += c;
	return out;
}

static std::string ChildrenToJson (const std::vector<ChildRec>& kids)
{
	std::string out = "[";
	for (size_t i = 0; i < kids.size (); ++i)
		out += (i ? "," : "") + std::string ("{\"id\":") + std::to_string (kids[i].id) + ",\"class\":" + JsonStr (kids[i].cls) + ",\"text\":" + JsonStr (kids[i].text) + "}";
	return out + "]";
}

#endif

// --- Arms: what to do with the next dialog(s) -------------------------------------------------------------------------

enum class FieldKind { Text, Long, Real };

// Set writes the value through DG (no event). The others are real input through the control's window.
enum class Act { Set, Click, Check, Type, Row, Choose };

struct Field {
	short         panel = 0;      // 0 = the dialog itself (Windows dialogs: always 0, item = control id)
	short         item  = 0;
	FieldKind     kind  = FieldKind::Text;
	GS::UniString text;
	Int32         longVal = 0;
	double        realVal = 0.0;
	Act           act   = Act::Set;
	std::string   find;           // instead of panel/item: the label or text of the item, or "class:TextEdit"
	int           nth   = 0;      // with find: which match, 1-based; 0 = there must be exactly one
	bool          opens = false;  // Click: it opens a dialog that the next (nested) step handles
};

struct Arm {
	GS::UniString      title;               // exact, or "*" (any dialog; cancel only, no fields)
	std::vector<Field> fields;
	std::vector<SettingsHook::Write> element;   // fields of the element a tool settings dialog holds
	bool               live   = false;      // stays open and takes commands from a file until told to close
	bool               nested = false;      // only for a dialog opened from a dialog that Dialog Surfer is working on
	std::string        press = "none";      // accept | cancel | none | <button text>
	unsigned long long expires = 0;         // NowMs deadline; 0 = never (arm file)
};

static std::deque<Arm> gArms;               // JSON-armed steps, applied in order, one per dialog

struct Result {
	GS::UniString state = "idle";           // idle | armed | applied | expired | refused
	GS::UniString title;                    // the arm's title
	GS::UniString dialog;                   // the title of the dialog it was applied to
	GS::UniString kind;                     // dg | windows
	GS::UniString press;
	GS::UniString message;
	GS::Array<GS::ObjectState> readBack;
};

static Result gLast;
static std::vector<Result> gHistory;        // every dialog handled since the last arm, in the order they finished

static bool gSequenceFailed = false;       // one step failed: the dialogs under it are cancelled too
static bool RunWorking ();       // a dialog is being filled: a prompt now is not the one after OK
static bool NestedNow ();        // a dialog is open on top of one that Dialog Surfer is working on

static bool ArmMatches (const Arm& arm, const GS::UniString& title, bool prompt)
{
	if (prompt && arm.title == "*" && arm.press != "cancel") return false;     // a prompt is confirmed only by its exact title
	if (arm.nested && !NestedNow ()) return false;
	if (prompt && !arm.nested && RunWorking ()) return false;
	return arm.title == "*" || arm.title == title;
}

static bool WildcardOk (const Arm& arm)
{
	return arm.title != "*" || arm.nested || (arm.fields.empty () && arm.element.empty () && arm.press == "cancel");
}

static bool ParseAddress (const std::string& addr, Field& f)
{
	size_t slash = addr.find ('/');
	if (slash == std::string::npos) { f.panel = 0; f.item = (short) atoi (addr.c_str ()); }
	else { f.panel = (short) atoi (addr.substr (0, slash).c_str ()); f.item = (short) atoi (addr.substr (slash + 1).c_str ()); }
	return f.item > 0;
}

// Reads %TEMP%\DialogSurfer.arm if present. Returns false when there is none.
static bool ReadArmFile (Arm& arm, PathStr& pathOut)
{
	pathOut = TempPath ("DialogSurfer.arm");
	FILE* f = OpenShared (pathOut, "rb");
	if (f == nullptr) return false;
	std::string all;
	char chunk[1024];
	size_t n;
	while ((n = fread (chunk, 1, sizeof (chunk), f)) > 0) all.append (chunk, n);
	fclose (f);
	if (all.size () >= 3 && (unsigned char) all[0] == 0xEF) all.erase (0, 3);

	size_t pos = 0;
	while (pos < all.size ()) {
		size_t eol = all.find ('\n', pos);
		std::string line = all.substr (pos, eol == std::string::npos ? std::string::npos : eol - pos);
		pos = (eol == std::string::npos) ? all.size () : eol + 1;
		while (!line.empty () && (line.back () == '\r' || line.back () == ' ')) line.pop_back ();
		size_t eq = line.find ('=');
		if (line.rfind ("title=", 0) == 0) { arm.title = GS::UniString (line.substr (6).c_str (), CC_UTF8); continue; }
		if (line.rfind ("press=", 0) == 0) { arm.press = line.substr (6); continue; }
		if (eq == std::string::npos) continue;
		Field fld;
		std::string value = line.substr (eq + 1);
		if (line.rfind ("set ", 0) == 0)       { fld.kind = FieldKind::Text; fld.text = GS::UniString (value.c_str (), CC_UTF8); }
		else if (line.rfind ("long ", 0) == 0) { fld.kind = FieldKind::Long; fld.longVal = atol (value.c_str ()); }
		else if (line.rfind ("real ", 0) == 0) { fld.kind = FieldKind::Real; fld.realVal = atof (value.c_str ()); }
		else continue;
		size_t sp = line.find (' ');
		if (ParseAddress (line.substr (sp + 1, eq - sp - 1), fld)) arm.fields.push_back (fld);
	}
	return true;
}

static void StartResult (const Arm& arm, const GS::UniString& dialog, const char* kind)
{
	gLast = Result ();
	gLast.title  = arm.title;
	gLast.dialog = dialog;
	gLast.kind   = kind;
	gLast.press  = GS::UniString (arm.press.c_str (), CC_UTF8);
}

#if defined (WINDOWS)
static HWND FindChildById (const std::vector<ChildRec>& kids, int id)
{
	for (const ChildRec& k : kids) if (k.id == id) return k.hwnd;
	return nullptr;
}

static void ClickButton (HWND button)
{
	HWND parent = GetParent (button);
	PostMessageW (parent, WM_COMMAND, MAKEWPARAM (GetDlgCtrlID (button), BN_CLICKED), (LPARAM) button);
}

static void PressPromptButton (HWND prompt, HWND button)         // task dialogs keep their buttons in an inner window
{
	if (GetParent (button) == prompt) ClickButton (button);
	else PostMessageW (button, BM_CLICK, 0, 0);
}

static void CancelPrompt (HWND prompt)
{
	std::vector<HWND> buttons;
	for (const ChildRec& k : Children (prompt)) {
		if (k.cls != "Button" || !IsWindowVisible (k.hwnd) || !IsWindowEnabled (k.hwnd)) continue;
		if (k.id == IDCANCEL) { PressPromptButton (prompt, k.hwnd); return; }
		const LONG kind = GetWindowLongW (k.hwnd, GWL_STYLE) & BS_TYPEMASK;
		if (kind == BS_PUSHBUTTON || kind == BS_DEFPUSHBUTTON || kind == BS_OWNERDRAW) buttons.push_back (k.hwnd);
	}
	if (buttons.size () == 1) PressPromptButton (prompt, buttons.front ());      // only one way on: nothing is being chosen
	else PostMessageW (prompt, WM_CLOSE, 0, 0);
}

// The prompt that a step answered: if it is still there a while later, it is cancelled and the step has failed.
struct PromptWatch { HWND hwnd = nullptr; unsigned long long since = 0; int cancels = 0; };
static PromptWatch gPrompt;

static void ScheduleTick ();

static void ApplyToWindowsInner (const WinRec& w, const Arm& arm)
{
	StartResult (arm, GS::UniString (w.title.c_str (), CC_UTF8), "windows");
	std::vector<ChildRec> kids = Children (w.hwnd);
	bool fieldFailed = false;
	for (const Field& f : arm.fields) {
		GS::ObjectState rb ("panel", (Int32) 0, "item", (Int32) f.item);
		HWND c = FindChildById (kids, f.item);
		if (c == nullptr || f.act != Act::Set || f.kind != FieldKind::Text || !f.find.empty ()) {
			fieldFailed = true;
			rb.Add ("error", GS::UniString (c == nullptr ? "control not found" : "Windows dialogs take text only"));
			gLast.readBack.Push (rb);
			continue;
		}
		SendMessageW (c, WM_SETTEXT, 0, (LPARAM) f.text.ToUStr ().Get ());
		rb.Add ("text", GS::UniString (WinText (c).c_str (), CC_UTF8));
		Log ("[arm] win set " + std::to_string (f.item) + " -> read back: " + WinText (c));
		gLast.readBack.Push (rb);
	}
	bool cancel = arm.press == "cancel";
	if (fieldFailed || !arm.element.empty ()) {              // never confirm a prompt that was not filled as asked
		gLast.state   = "failed";
		gLast.message = "not every field could be set. Prompt cancelled, nothing confirmed";
		gSequenceFailed = true;
		gArms.clear ();
		cancel = true;
	} else {
		gLast.state = "applied";
	}
	if (arm.press == "none" && !cancel) { Log ("[arm] no press"); return; }

	// Archicad's alerts keep their unused buttons, hidden and disabled: a plain "OK" alert has a hidden Cancel (seen live).
	if (cancel) { CancelPrompt (w.hwnd); return; }
	kids.erase (std::remove_if (kids.begin (), kids.end (), [] (const ChildRec& k) {
		return !IsWindowVisible (k.hwnd) || !IsWindowEnabled (k.hwnd); }), kids.end ());
	HWND button = nullptr;
	if (arm.press == "accept") {
		button = FindChildById (kids, IDOK);
		if (button == nullptr)
			for (const ChildRec& k : kids)
				if (k.cls == "Button" && (GetWindowLongW (k.hwnd, GWL_STYLE) & BS_TYPEMASK) == BS_DEFPUSHBUTTON) { button = k.hwnd; break; }
	} else {
		for (const ChildRec& k : kids)
			if (k.cls == "Button" && StripAmp (k.text) == StripAmp (arm.press)) { button = k.hwnd; break; }
	}
	if (button != nullptr) {
		Log ("[arm] win click: " + WinText (button));
		PressPromptButton (w.hwnd, button);
	} else {
		Log ("[arm] win: button not found, prompt cancelled: " + arm.press);
		gLast.state   = "failed";
		gLast.message = "button not found. Prompt cancelled";
		gSequenceFailed = true;
		gArms.clear ();
		CancelPrompt (w.hwnd);
	}
}

static void ApplyToWindows (const WinRec& w, const Arm& arm)
{
	ApplyToWindowsInner (w, arm);
	gHistory.push_back (gLast);
	if (arm.press == "none" && gLast.state == "applied") return;
	gPrompt = PromptWatch ();
	gPrompt.hwnd  = w.hwnd;
	gPrompt.since = NowMs ();
	ScheduleTick ();
}

static void WatchPrompt ()
{
	if (gPrompt.hwnd == nullptr) return;
	if (!IsWindow (gPrompt.hwnd) || !IsWindowVisible (gPrompt.hwnd) || gPrompt.cancels >= 3) { gPrompt.hwnd = nullptr; return; }
	ScheduleTick ();
	// Another prompt over it ("Overwrite?") gets time for its own step.
	const unsigned long long wait = IsWindowEnabled (gPrompt.hwnd) ? 2000 : 15000;
	if (NowMs () - gPrompt.since < wait) return;
	++gPrompt.cancels;
	gPrompt.since = NowMs ();
	Log ("[arm] the prompt is still open: cancelling");
	gSequenceFailed = true;
	gArms.clear ();
	gLast.state   = "failed";
	gLast.message = "the prompt did not close. Prompt cancelled";
	if (gPrompt.cancels == 1) gHistory.push_back (gLast);
	std::vector<WinRec> wins = NonDGDialogs ();
	CancelPrompt (IsWindowEnabled (gPrompt.hwnd) || wins.empty () ? gPrompt.hwnd : FrontWindow (wins).hwnd);
}

#endif

// --- Runs: working through one dialog's fields ------------------------------------------------------------------------
// A click is posted, not sent, so the timer callback returns before Archicad acts on it. The Run then waits a moment and
// checks. While a nested dialog is open (gDepth above the Run's own depth) the Run rests; it goes on when that one closes.

static const unsigned long long kSettleMs = 300;
static const unsigned long long kOpensMs  = 5000;    // how long a click with "opens" may take to open its dialog

struct Run {
	int                depth = 0;
	Arm                arm;
	Result             res;
	size_t             next     = 0;        // the field to do now
	bool               waiting  = false;    // that field was clicked; check it on the next tick
	int                tries    = 0;
	unsigned long long asked    = 0;        // when this field was first tried
	int                moves    = 0;        // rounds of arrow keys sent for this field
	bool               unfolded = false;    // its section was opened for it
	bool               replied  = false;    // live: the client has the answer
	std::string        livePress;           // live: what to press after this command
	size_t             armsLeft = 0;        // gArms.size () when an "opens" click was made
	unsigned long long clicked  = 0;
	bool               busy     = false;    // on the call stack: never erase it
	bool               dead     = false;    // recorded: nothing more to do
	short              dialogId = 0;        // it acts on this dialog only
	bool               closing  = false;    // OK or Cancel was pressed; recorded once the dialog has really closed
	std::string        endState;            // applied | failed, with endMessage
	std::string        endMessage;
	unsigned long long pressed  = 0;        // when it was pressed, or when a stuck dialog was last cancelled
	int                cancels  = 0;
	unsigned int       hookChanges = 0;
};

static std::list<Run> gRuns;                // a list: references stay valid while nested dialogs add Runs
static int  gDepth = 0;                     // open modal dialogs and prompts, as the observer counts them

static void ScheduleTick ();

static bool HasRunHere () { return !gRuns.empty () && gRuns.back ().depth == gDepth; }

static bool NestedNow ()                    // exactly the dialog that a click with "opens" is waiting for
{
	if (gRuns.empty ()) return false;
	const Run& r = gRuns.back ();
	return !r.closing && r.waiting && gDepth == r.depth + 1 && r.next < r.arm.fields.size () && r.arm.fields[r.next].opens;
}

static bool RunWorking () { return !gRuns.empty () && !gRuns.back ().closing; }

static void ResetSequence ()
{
	if (!gRuns.empty ()) return;
	gSequenceFailed = false;
	gHistory.clear ();
}

// The DG dialog that takes input now; nullptr when a prompt or Windows dialog lies over all of them (they are disabled then).
static DG::ModalDialog* TopModal ()
{
	DG::ModalDialog* top = nullptr;
	for (DG::ModalDialog* d = DG::GetFirstModalDialog (); d != nullptr; d = d->GetNextModalDialog ()) {
#if defined (WINDOWS)
		const HWND h = reinterpret_cast<HWND> (DGGetDialogWindow (d->GetId ()));
		if (h == nullptr || !IsWindowEnabled (h)) continue;
#endif
		top = d;
	}
	return top;
}

struct Target {
	short      panel = 0;
	short      item  = 0;
	short      type  = 0;             // DG_ITM_...
	std::string cls;
};

static std::string Norm (const std::string& s)       // trimmed, no trailing colon, ASCII lower case
{
	size_t a = 0, b = s.size ();
	while (a < b && (s[a] == ' ' || s[a] == '\t')) ++a;
	while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == ':')) --b;
	std::string out = s.substr (a, b - a);
	for (char& c : out) if (c >= 'A' && c <= 'Z') c = (char) (c + 32);
	return out;
}

static bool Fits (Act act, short type)
{
	switch (act) {
		case Act::Type:   return type == DG_ITM_EDITTEXT;
		case Act::Check:  return type == DG_ITM_CHECKBOX || type == DG_ITM_RADIOBUTTON;
		case Act::Choose: return type == DG_ITM_POPUPCONTROL || type == DG_ITM_USERCONTROL;
		case Act::Row:    return type == DG_ITM_LISTBOX || type == DG_ITM_TREEVIEW || type == DG_ITM_LISTVIEW;
		case Act::Click:  return type == DG_ITM_BUTTON;
		default:          return true;
	}
}

// Finds the item a field names. Returns "" or what went wrong.
static std::string Resolve (const DG::Panel& dialog, const Field& f, Target& t)
{
	const short panelId = f.panel != 0 ? f.panel : dialog.GetId ();
	std::vector<ItemRec> recs;
	WalkPanel (dialog, 0, recs);
	const ItemRec* hit = nullptr;
	if (!f.find.empty ()) {
		const bool byClass = f.find.rfind ("class:", 0) == 0;
		const std::string want = byClass ? f.find.substr (6) : Norm (f.find);
		std::vector<const ItemRec*> hits;
		for (const ItemRec& r : recs) {
			if (!r.visible || IsTextClass (r.cls) || (f.panel != 0 && r.panel != f.panel)) continue;
			if (byClass ? r.cls.find (want) != std::string::npos : (Norm (r.text) == want || Norm (r.label) == want)) hits.push_back (&r);
		}
		if (hits.empty ()) return "no item found for \"" + f.find + "\"";
		if (f.nth == 0 && hits.size () > 1 && f.act != Act::Set) {     // a label belongs to a whole row: keep what this action can use
			std::vector<const ItemRec*> fit;
			for (const ItemRec* r : hits) if (Fits (f.act, DGGetDialogItemType (r->panel, r->item))) fit.push_back (r);
			if (fit.size () == 1) hits = fit;
		}
		if (f.nth == 0 && hits.size () > 1) return std::to_string (hits.size ()) + " items match \"" + f.find + "\": give nth or panel";
		const size_t k = f.nth > 0 ? (size_t) f.nth - 1 : 0;
		if (k >= hits.size ()) return "only " + std::to_string (hits.size ()) + " items match \"" + f.find + "\"";
		hit = hits[k];
	} else {
		for (const ItemRec& r : recs) if (r.panel == panelId && r.item == f.item) hit = &r;
	}
	if (hit == nullptr) return "item " + std::to_string (panelId) + "/" + std::to_string (f.item) + " not found";
	t.panel = hit->panel;
	t.item  = hit->item;
	t.type  = DGGetDialogItemType (t.panel, t.item);
	t.cls   = hit->cls;
	return std::string ();
}

#if defined (WINDOWS)

static RECT ScreenRect (short panelId, short itemId)
{
	DG::NativeUnit l, t, r, b;
	DGGetItemNativeRectInScreenSpace (panelId, itemId, &l, &t, &r, &b);
	return { l.GetValue (), t.GetValue (), r.GetValue (), b.GetValue () };
}

// The control's own window, from DG itself. Else by control id on its panel, checked by position, or the child window at the same place.
static HWND ItemWindow (short panelId, short itemId)
{
	const HWND own = DGGetDialogItemWindow (panelId, itemId);
	if (own != nullptr && IsWindow (own)) return own;
	const RECT want = ScreenRect (panelId, itemId);
	const LONG cx = (want.left + want.right) / 2, cy = (want.top + want.bottom) / 2;
	const HWND panelWnd = reinterpret_cast<HWND> (DGGetDialogWindow (panelId));
	if (panelWnd == nullptr || !IsWindow (panelWnd)) return nullptr;
	const HWND byId = GetDlgItem (panelWnd, itemId);
	if (byId != nullptr) {
		RECT r;
		GetWindowRect (byId, &r);
		if (cx >= r.left && cx <= r.right && cy >= r.top && cy <= r.bottom) return byId;
	}
	for (const ChildRec& k : Children (panelWnd)) {
		RECT r;
		if (!IsWindowVisible (k.hwnd) || !GetWindowRect (k.hwnd, &r)) continue;
		if (abs (r.left - want.left) <= 3 && abs (r.top - want.top) <= 3 && abs (r.right - want.right) <= 3 && abs (r.bottom - want.bottom) <= 3) return k.hwnd;
	}
	return nullptr;
}

static std::string WindowClassOf (short panelId, short itemId)
{
	const HWND h = ItemWindow (panelId, itemId);
	return h != nullptr ? WinClass (h) : std::string ();
}

static bool ClickAt (HWND root, POINT screen)                   // posts a left click to the innermost window there
{
	HWND h = root;
	for (int depth = 0; depth < 8; ++depth) {
		POINT c = screen;
		ScreenToClient (h, &c);
		const HWND child = ChildWindowFromPointEx (h, c, CWP_SKIPINVISIBLE | CWP_SKIPTRANSPARENT);
		if (child == nullptr || child == h) break;
		h = child;
	}
	POINT c = screen;
	ScreenToClient (h, &c);
	const LPARAM lp = MAKELPARAM (c.x, c.y);
	return PostMessageW (h, WM_LBUTTONDOWN, MK_LBUTTON, lp) && PostMessageW (h, WM_LBUTTONUP, 0, lp);
}

// Three ways to click; the check of a check box tells whether one worked. Buttons use the first that applies.
static bool ClickItem (HWND h, int method)
{
	if (WinClass (h) == "Button") {
		const LONG kind = GetWindowLongW (h, GWL_STYLE) & BS_TYPEMASK;
		const bool plain = kind == BS_PUSHBUTTON || kind == BS_DEFPUSHBUTTON || kind == BS_OWNERDRAW;
		if (method == 0) {
			if (plain) { ClickButton (h); return true; }
			return PostMessageW (h, BM_CLICK, 0, 0) != 0;
		}
		if (method == 1) {
			if (plain) return PostMessageW (h, BM_CLICK, 0, 0) != 0;
			ClickButton (h);
			return true;
		}
	}
	RECT r;
	if (!GetWindowRect (h, &r)) return false;
	return ClickAt (h, { (r.left + r.right) / 2, (r.top + r.bottom) / 2 });
}

static HWND EditWindow (HWND h)                                 // the edit itself, or the one inside a compound control
{
	auto isEdit = [] (const std::string& c) { return c == "Edit" || c.rfind ("RichEdit", 0) == 0 || c.rfind ("RICHEDIT", 0) == 0; };
	if (isEdit (WinClass (h))) return h;
	for (const ChildRec& k : Children (h)) if (isEdit (k.cls)) return k.hwnd;
	return nullptr;
}

#else
static std::string WindowClassOf (short, short) { return std::string (); }
#endif

// List rows and tree rows by text.
static short FindListRow (const Target& t, const Field& f)          // 0 = none, -1 = more than one
{
	const short n = DGListGetItemCount (t.panel, t.item);
	if (f.text.IsEmpty ()) return f.longVal >= 1 && f.longVal <= n ? (short) f.longVal : (short) 0;
	const std::string want = Norm (U8 (f.text));
	const short cols = DGListGetTabFieldCount (t.panel, t.item);
	short hit = 0;
	for (short i = 1; i <= n; ++i) {
		bool same = Norm (U8 (DGListGetItemText (t.panel, t.item, i))) == want;
		for (short c = 1; c <= cols && !same; ++c) same = Norm (U8 (DGListGetTabItemText (t.panel, t.item, i, c))) == want;
		if (same && hit != 0) return -1;
		if (same) hit = i;
	}
	return hit;
}

static Int32 FindTreeRow (const Target& t, const std::string& want, bool& several)
{
	Int32 hit = DG_TVI_NONE;
	several = false;
	std::vector<Int32> stack;
	Int32 first = DGTreeViewGetItem (t.panel, t.item, DG_TVI_ROOT, DG_TVG_CHILD);
	if (IsNode (first)) stack.push_back (first);
	for (int guard = 0; !stack.empty () && guard < 20000; ++guard) {
		const Int32 node = stack.back ();
		stack.pop_back ();
		if (Norm (U8 (DGTreeViewGetItemText (t.panel, t.item, node))) == want) {
			if (IsNode (hit)) { several = true; return hit; }
			hit = node;
		}
		const Int32 next  = DGTreeViewGetItem (t.panel, t.item, node, DG_TVG_NEXT);
		const Int32 child = DGTreeViewGetItem (t.panel, t.item, node, DG_TVG_CHILD);
		if (IsNode (next))  stack.push_back (next);
		if (IsNode (child)) stack.push_back (child);
	}
	return hit;
}

// Whether an edit shows what was asked. Number edits reformat, and may show fewer decimals than were given.
static bool TextKept (const std::string& cls, const GS::UniString& beforeU, const GS::UniString& wantU, const GS::UniString& gotU)
{
	if (gotU == wantU) return true;
	if (cls.find ("TextEdit") != std::string::npos || cls.find ("SearchEdit") != std::string::npos) return false;
	std::string want = Norm (U8 (wantU)), got = Norm (U8 (gotU));
	for (char& c : want) if (c == ',') c = '.';
	for (char& c : got)  if (c == ',') c = '.';
	char* endW = nullptr;
	char* endG = nullptr;
	const double w = strtod (want.c_str (), &endW), g = strtod (got.c_str (), &endG);
	if (endW == want.c_str () || endG == got.c_str () || *endW != 0 || strpbrk (endG, "0123456789") != nullptr) return false;     // a unit may follow: 45.00°
	if (fabs (w - g) < 1e-9) return true;
	if (gotU == beforeU) return false;                         // unchanged: refused, not rounded
	auto decimals = [] (const std::string& t) { const size_t dot = t.find ('.'); return dot == std::string::npos ? (size_t) 0 : t.size () - dot - 1; };
	return decimals (want) > decimals (got) && fabs (w - g) <= 0.51 * pow (10.0, -(double) decimals (got));
}

enum class Step { Done, Wait, Failed };

// Opens the folded section of a settings dialog that holds this panel. True when it had to.
static bool Unfold (const DG::ModalDialog& d, short panelId)
{
	short tabId = 0;
	for (short i = 0; i < d.GetItemCount (); ++i) {
		DG::TabControl* tab = dynamic_cast<DG::TabControl*> (d.GetItem (i));
		if (tab == nullptr) continue;
		for (short k = 1; k <= tab->GetItemCount (); ++k) {
			DG::TabPage* page = tab->GetTabPage (k);
			if (page != nullptr && page->GetId () == panelId) tabId = tab->GetId ();
		}
	}
	if (tabId == 0) return false;
	for (short i = 0; i < d.GetItemCount (); ++i) {             // the title bar is the item before its page
		UC::RollDown* bar = dynamic_cast<UC::RollDown*> (d.GetItem (i));
		if (bar == nullptr || bar->GetId () != tabId - 1 || bar->IsExpanded ()) continue;
#if defined (WINDOWS)
		const HWND h = ItemWindow (d.GetId (), bar->GetId ());     // Expand () leaves a table in it without its edits
		if (h != nullptr && ClickItem (h, 2)) return true;
#endif
		bar->Expand ();
		return true;
	}
	return false;
}

#if defined (WINDOWS)
// The small list a picker button opens. While it is open its dialog does not react.
static BOOL CALLBACK FindPickerList (HWND h, LPARAM lp)
{
	const std::string cls = WinClass (h);
	if (!IsWindowVisible (h) || (cls != "UC263PALETTE" && cls != "UC257")) return TRUE;
	for (const ChildRec& k : Children (h)) if (k.cls == "ListBox") { *reinterpret_cast<HWND*> (lp) = k.hwnd; return FALSE; }
	return TRUE;
}

static HWND PickerList ()
{
	HWND list = nullptr;
	EnumThreadWindows (GetCurrentThreadId (), FindPickerList, reinterpret_cast<LPARAM> (&list));
	return list;
}

static void PostKey (HWND h, WPARAM key) { PostMessageW (h, WM_KEYDOWN, key, 1); PostMessageW (h, WM_KEYUP, key, 1); }

static void ClosePicker () { const HWND list = PickerList (); if (list != nullptr) PostKey (list, VK_ESCAPE); }
#else
static void ClosePicker () {}
#endif

static Step Clicked (Run& run)
{
	run.waiting = true;
	run.clicked = NowMs ();
	++run.tries;
	return Step::Wait;
}

// One field, or its check after a click. why: the reason when it fails.
static Step DoField (const DG::ModalDialog& d, Run& run, const Field& f, std::string& why)
{
	// After a click that opens a dialog, first see that the nested step was used. Tick only runs once it has closed.
	if (f.act == Act::Click && run.waiting) {
		if (!f.opens || gArms.size () < run.armsLeft) return Step::Done;
		if (NowMs () - run.clicked < kOpensMs) return Step::Wait;
		why = "the click did not open the expected dialog";
		return Step::Failed;
	}

	// What a click or a search brings up may need a moment (the edit on a table row, a filtered list).
	if (run.asked == 0) run.asked = NowMs ();
	const bool early = f.act != Act::Set && NowMs () - run.asked < 1500;
	Target t;
	why = Resolve (d, f, t);
	if (!why.empty ()) return early ? Step::Wait : Step::Failed;
	const std::string at = std::to_string (t.panel) + "/" + std::to_string (t.item);
	GS::ObjectState rb ("panel", (Int32) t.panel, "item", (Int32) t.item);
	auto done = [&] (const std::string& what) {
		Log ("[run] " + at + " " + what);
		run.res.readBack.Push (rb);
		return Step::Done;
	};

	if (f.act == Act::Set) {
		switch (f.kind) {
			case FieldKind::Text: {
				const GS::UniString before = DGGetItemText (t.panel, t.item);
				DGSetItemText (t.panel, t.item, f.text);
				const GS::UniString got = DGGetItemText (t.panel, t.item);
				rb.Add ("text", got);
				done ("text -> " + U8 (got));
				if (TextKept (t.cls, before, f.text, got)) return Step::Done;
				why = "item " + at + " did not keep the text";
				return Step::Failed;
			}
			case FieldKind::Long: {
				DGSetItemValLong (t.panel, t.item, f.longVal);
				const Int32 got = DGGetItemValLong (t.panel, t.item);
				rb.Add ("long", got);
				done ("long " + std::to_string (f.longVal) + " -> " + std::to_string (got));
				if (got == f.longVal) return Step::Done;
				why = "item " + at + " did not keep the value";
				return Step::Failed;
			}
			case FieldKind::Real: {
				DGSetItemValDouble (t.panel, t.item, f.realVal);
				const double got = DGGetItemValDouble (t.panel, t.item);
				rb.Add ("real", got);
				done ("real " + std::to_string (f.realVal) + " -> " + std::to_string (got));
				if (fabs (got - f.realVal) <= 1e-6 * (1.0 + fabs (f.realVal))) return Step::Done;
				why = "item " + at + " did not keep the value";
				return Step::Failed;
			}
		}
	}

#if !defined (WINDOWS)
	why = "real input is Windows only for now";
	return Step::Failed;
#else
	if (!run.unfolded && Unfold (d, t.panel)) { run.unfolded = true; run.asked = NowMs (); return Step::Wait; }
	if (DGIsItemVisible (t.panel, t.item) == 0) { why = "item " + at + " is hidden"; return early ? Step::Wait : Step::Failed; }
	if (!DGIsItemEnabled (t.panel, t.item)) { why = "item " + at + " is disabled"; return early ? Step::Wait : Step::Failed; }
	const HWND h = ItemWindow (t.panel, t.item);
	if (h == nullptr) { why = "item " + at + " (" + t.cls + ") has no window to click"; return Step::Failed; }

	switch (f.act) {
		case Act::Click:
			run.armsLeft = gArms.size ();
			if (f.opens && (gArms.empty () || !gArms.front ().nested)) { why = "a click with opens needs a nested step after this one"; return Step::Failed; }
			if (!ClickItem (h, 0)) { why = "the click on " + at + " was not taken"; return Step::Failed; }
			rb.Add ("clickPosted", true);                       // whether it had an effect only the result shows
			done ("click posted");
			return Clicked (run);

		case Act::Check: {
			const bool on = DGGetItemValLong (t.panel, t.item) != 0;
			if (on == (f.longVal != 0)) { rb.Add ("check", on); return done (on ? "checked" : "not checked"); }
			if (run.tries >= 3 || !ClickItem (h, run.tries)) { why = "clicking " + at + " does not change it"; return Step::Failed; }
			return Clicked (run);
		}

		case Act::Type: {
			const HWND edit = EditWindow (h);
			if (edit == nullptr) { why = "item " + at + " is not an edit"; return Step::Failed; }
			const GS::UniString shown = DGGetItemText (t.panel, t.item);
			const HWND before = GetFocus ();
			SetFocus (edit);
			SendMessageW (edit, EM_SETSEL, 0, -1);
			SendMessageW (edit, EM_REPLACESEL, TRUE, (LPARAM) f.text.ToUStr ().Get ());     // like typing: every kind of edit reports the change
			if (run.dead || !IsWindow (edit)) { why = "the dialog closed while typing"; return Step::Failed; }
			SetFocus (before != nullptr && before != edit && IsWindow (before) ? before : GetParent (edit));   // number edits take the value when they lose focus
			if (run.dead) { why = "the dialog closed while typing"; return Step::Failed; }
			const GS::UniString got = DGGetItemText (t.panel, t.item);
			rb.Add ("text", got);
			if (!TextKept (t.cls, shown, f.text, got)) { why = "item " + at + " did not keep the text"; return Step::Failed; }
			return done ("typed -> " + U8 (got));
		}

		case Act::Row: {
			short l = 0, top = 0, r = 0, b = 0;
			bool selected = false;
			std::string text;
			if (t.type == DG_ITM_LISTBOX) {
				const short row = FindListRow (t, f);
				if (row == 0 && early) return Step::Wait;
				if (row <= 0) { why = (row == 0 ? "no such row in " : "more than one row has this text (use rowIndex) in ") + at; return Step::Failed; }
				text = U8 (DGListGetItemText (t.panel, t.item, row));
				selected = DGListGetSelCount (t.panel, t.item) == 1 && DGListGetSelected (t.panel, t.item, DG_LIST_TOP) == row;
				if (!selected) {
					DGListSetScrollPosition (t.panel, t.item, row);
					DGListGetItemRect (t.panel, t.item, row, &l, &top, &r, &b);
				}
			} else if (t.type == DG_ITM_TREEVIEW) {
				bool several = false;
				const Int32 node = FindTreeRow (t, Norm (U8 (f.text)), several);
				if (!IsNode (node) && early) return Step::Wait;
				if (!IsNode (node) || several) { why = (several ? "more than one row has this text in " : "no such row in ") + at; return Step::Failed; }
				text = U8 (DGTreeViewGetItemText (t.panel, t.item, node));
				selected = DGTreeViewGetSelected (t.panel, t.item, DG_TVI_ROOT) == node;
				if (!selected) {
					bool folded = false;
					for (Int32 up = DGTreeViewGetItem (t.panel, t.item, node, DG_TVG_PARENT); IsNode (up); up = DGTreeViewGetItem (t.panel, t.item, up, DG_TVG_PARENT))
						if (DGTreeViewIsItemExpanded (t.panel, t.item, up) == 0) { DGTreeViewExpandItem (t.panel, t.item, up); folded = true; }
					if (folded && early) return Step::Wait;
					DGTreeViewGetItemRect (t.panel, t.item, node, &l, &top, &r, &b);
					short bl = 0, bt = 0, br = 0, bb = 0;
					DGGetItemRect (t.panel, t.item, &bl, &bt, &br, &bb);
					const Int32 from = DGTreeViewGetScrollPosition (t.panel, t.item);
					const int off = (top + b) / 2 - (bb - bt) / 2, high = b > top ? b - top : 20;
					for (const int step : { off, off / high }) {     // the headers do not say whether the position counts pixels or rows
						if (top >= 0 && b <= bb - bt) break;
						DGTreeViewSetScrollPosition (t.panel, t.item, std::max<Int32> (0, from + step));
						DGTreeViewGetItemRect (t.panel, t.item, node, &l, &top, &r, &b);
					}
				}
			} else if (t.type == DG_ITM_LISTVIEW) {
				const short n = DGListViewGetItemCount (t.panel, t.item);
				short row = f.text.IsEmpty () ? (short) f.longVal : (short) 0;
				for (short i = 1; i <= n && !f.text.IsEmpty (); ++i) {
					if (Norm (U8 (DGListViewGetItemText (t.panel, t.item, i))) != Norm (U8 (f.text))) continue;
					if (row != 0) { why = "more than one entry has this text (use rowIndex) in " + at; return Step::Failed; }
					row = i;
				}
				if (row < 1 || row > n) { why = "no such entry in " + at; return early ? Step::Wait : Step::Failed; }
				text = U8 (DGListViewGetItemText (t.panel, t.item, row));
				selected = DGListViewGetSelCount (t.panel, t.item) == 1 && DGListViewGetSelected (t.panel, t.item, 0) == row;
				if (!selected) {                                  // its row rectangles are of no use; the arrow keys work
					HWND keys = h;
					for (const ChildRec& k : Children (h)) if (k.cls == "DGChildListViewClass") keys = k.hwnd;
					const int now = DGListViewGetSelCount (t.panel, t.item) > 0 ? DGListViewGetSelected (t.panel, t.item, 0) : 0;
					if (n < 2 || run.moves > 12) { why = "cannot go to that entry in " + at; return Step::Failed; }
					if (run.moves++ == 0 && abs (row - now) > 1) {    // to its neighbour, then one real key so that the dialog is told
						DGListViewSelectItem (t.panel, t.item, row > 1 ? (short) (row - 1) : (short) 2);
						return Step::Wait;
					}
					if (now == row) { PostKey (keys, row > 1 ? VK_LEFT : VK_RIGHT); return Step::Wait; }    // several selected
					for (int i = 0; i < abs (row - now); ++i) PostKey (keys, row > now ? VK_RIGHT : VK_LEFT);
					return Step::Wait;
				}
			} else {
				why = "item " + at + " (" + t.cls + ") is not a list or tree";
				return Step::Failed;
			}
			HWND box = nullptr;                                     // the Windows list box, which knows exactly where its rows are
			if (t.type == DG_ITM_LISTBOX) {
				if (WinClass (h) == "ListBox") box = h;
				else for (const ChildRec& k : Children (h)) if (k.cls == "ListBox") box = k.hwnd;
				if (box != nullptr && SendMessageW (box, LB_GETCOUNT, 0, 0) != DGListGetItemCount (t.panel, t.item)) box = nullptr;
			}
			// A row that is selected already is clicked once too: in a picker the click is what takes it, in a table it shows the edit.
			if (selected && (box == nullptr || run.tries > 0)) { rb.Add ("row", GS::UniString (text.c_str (), CC_UTF8)); return done ("row -> " + text); }
			if (box != nullptr) {
				const int index = FindListRow (t, f) - 1;
				RECT line, client;
				GetClientRect (box, &client);
				SendMessageW (box, LB_GETITEMRECT, (WPARAM) index, (LPARAM) &line);
				if (line.top < 0 || line.bottom > client.bottom) {
					SendMessageW (box, LB_SETTOPINDEX, (WPARAM) index, 0);
					SendMessageW (box, LB_GETITEMRECT, (WPARAM) index, (LPARAM) &line);
				}
				POINT at0 = { line.left + 20, (line.top + line.bottom) / 2 };
				const LRESULT under = SendMessageW (box, LB_ITEMFROMPOINT, 0, MAKELPARAM (at0.x, at0.y));
				// A click on the wrong row of a picker cannot be taken back: never click unless this row is there.
				if (index < 0 || HIWORD (under) != 0 || LOWORD (under) != index) { why = "the row in " + at + " is out of sight"; return early ? Step::Wait : Step::Failed; }
				if (run.tries >= 2) { why = "clicking the row in " + at + " does not select it"; return Step::Failed; }
				ClientToScreen (box, &at0);
				if (!ClickAt (box, at0)) { why = "the click on " + at + " was not taken"; return Step::Failed; }
				return Clicked (run);
			}
			// Row rectangles are relative to the panel (seen on lists, 2026-12-22); the item is the second try.
			if (run.tries >= 2 || r <= l || b <= top) { why = "clicking the row in " + at + " does not select it"; return Step::Failed; }
			short boxL = 0, boxT = 0, boxR = 0, boxB = 0;
			DGGetItemRect (t.panel, t.item, &boxL, &boxT, &boxR, &boxB);
			const RECT screen  = ScreenRect (t.panel, t.item);
			const double scale = boxR > boxL ? (double) (screen.right - screen.left) / (boxR - boxL) : 1.0;
			const double x = l + 12.0 - (run.tries == 0 ? boxL : 0);
			const double y = (top + b) / 2.0 - (run.tries == 0 ? boxT : 0);
			const POINT pt = { screen.left + (LONG) (x * scale), screen.top + (LONG) (y * scale) };
			if (!PtInRect (&screen, pt)) { ++run.tries; return run.tries >= 2 ? (why = "the row in " + at + " is out of sight", Step::Failed) : Step::Wait; }
			if (!ClickAt (h, pt)) { why = "the click on " + at + " was not taken"; return Step::Failed; }
			return Clicked (run);
		}

		case Act::Choose: {
			const bool popup = t.cls.find ("UC::Pop") != std::string::npos, cells = t.cls.find ("UC259") != std::string::npos, list = t.cls.find ("UC257") != std::string::npos;
			if (popup || cells || list) {
				int want = f.text.IsEmpty () ? (int) f.longVal : 0;
				if (want == 0 && popup) {
					const int n = (int) UCPopupGetItemCount (t.panel, t.item);
					for (int i = 1; i <= n && want == 0; ++i) if (Norm (U8 (UCPopupGetItemText (t.panel, t.item, (UIndex) i))) == Norm (U8 (f.text))) want = i;
				}
				if (want < 1) { why = popup ? "no such entry in the picker " + at : "the picker " + at + " takes a chooseIndex only"; return Step::Failed; }
				const int now = popup ? (int) UCPopupGetSelectedItem (t.panel, t.item) : (int) DGGetItemValLong (t.panel, t.item);
				const HWND open = PickerList ();
				if (now == want && open == nullptr) { rb.Add ("choose", (Int32) want); return done ("chosen -> " + std::to_string (want)); }
				if (cells) {
					const int cols = UC259GetCellNum (t.panel, t.item), rows = UC259GetRowNum (t.panel, t.item);
					if (cols < 1 || rows < 1 || want > cols * rows) { why = "the picker " + at + " has " + std::to_string (cols * rows) + " cells"; return Step::Failed; }
					if (!UC259IsCellEnabled (t.panel, t.item, (short) want)) { why = "that cell of " + at + " is disabled"; return Step::Failed; }
					if (run.tries >= 1) { why = "the picker " + at + " did not take the cell"; return Step::Failed; }
					const RECT box = ScreenRect (t.panel, t.item);
					const POINT pt = { box.left + (LONG) ((box.right - box.left) * (((want - 1) % cols) + 0.5) / cols), box.top + (LONG) ((box.bottom - box.top) * (((want - 1) / cols) + 0.5) / rows) };
					if (!ClickAt (h, pt)) { why = "the click on " + at + " was not taken"; return Step::Failed; }
					return Clicked (run);
				}
				if (run.tries == 0) {                             // 1: open its list
					if (!ClickItem (h, 2)) { why = "the click on " + at + " was not taken"; return Step::Failed; }
					return Clicked (run);
				}
				if (run.tries == 1 && open != nullptr) {          // 2: go to the row with the keys
					const int n = (int) SendMessageW (open, LB_GETCOUNT, 0, 0);
					if (want > n) { why = "the picker " + at + " has " + std::to_string (n) + " entries"; return Step::Failed; }
					const int at0 = (int) SendMessageW (open, LB_GETCURSEL, 0, 0), diff = want - 1 - at0;
					if (diff != 0) {                              // Enter takes the row only a moment after the arrow keys
						if (++run.moves > 8) { why = "the picker " + at + " does not go to that entry"; return Step::Failed; }
						for (int i = 0; i < abs (diff); ++i) PostKey (open, diff > 0 ? VK_DOWN : VK_UP);
						return Step::Wait;
					}
					PostKey (open, VK_RETURN);
					return Clicked (run);
				}
				if (NowMs () - run.clicked < 2000) return Step::Wait;
				why = run.tries == 1 ? "the picker " + at + " did not open" : "the picker " + at + " did not take the entry (it shows " + std::to_string (now) + ")";
				return Step::Failed;
			}
			if (t.type != DG_ITM_POPUPCONTROL) { why = "item " + at + " (" + t.cls + ") is not a pop-up"; return Step::Failed; }
			const short n = DGPopUpGetItemCount (t.panel, t.item);
			short want = f.text.IsEmpty () ? (short) f.longVal : (short) 0;
			for (short i = 1; i <= n && want == 0; ++i)
				if (Norm (U8 (DGPopUpGetItemText (t.panel, t.item, i))) == Norm (U8 (f.text))) want = i;
			if (want < 1 || want > n) { why = "no such entry in the pop-up " + at; return Step::Failed; }
			const short now = DGPopUpGetSelected (t.panel, t.item);
			if (now == want) {
				rb.Add ("choose", DGPopUpGetItemText (t.panel, t.item, want));
				return done ("chosen -> " + U8 (DGPopUpGetItemText (t.panel, t.item, want)));
			}
			if (run.tries >= 1) { why = "the pop-up " + at + " did not take the entry"; return Step::Failed; }
			if (WinClass (h) == "ComboBox") {
				// All that a pick with the mouse sends. SELCHANGE alone shows the new entry, but Archicad never hears of it (seen live).
				const HWND parent = GetParent (h);
				const int  id     = GetDlgCtrlID (h);
				SendMessageW (parent, WM_COMMAND, MAKEWPARAM (id, CBN_DROPDOWN), (LPARAM) h);
				if (run.dead || !IsWindow (h)) { why = "the dialog closed while choosing"; return Step::Failed; }
				SendMessageW (h, CB_SETCURSEL, (WPARAM) (want - 1), 0);
				for (const int note : { CBN_SELENDOK, CBN_SELCHANGE, CBN_CLOSEUP }) PostMessageW (parent, WM_COMMAND, MAKEWPARAM (id, note), (LPARAM) h);
			} else {                                             // step there with the arrow keys, separators skipped
				int steps = 0;
				for (short i = now; i != want; i = (short) (i + (want > now ? 1 : -1))) {
					const short to = (short) (i + (want > now ? 1 : -1));
					if (to == want || !DGPopUpIsSeparatorItem (t.panel, t.item, to)) ++steps;
				}
				SetFocus (h);
				const WPARAM key = want > now ? VK_DOWN : VK_UP;
				for (int i = 0; i < steps; ++i) { PostMessageW (h, WM_KEYDOWN, key, 0); PostMessageW (h, WM_KEYUP, key, 0); }
			}
			return Clicked (run);
		}

		case Act::Set: break;
	}
	return Step::Done;
#endif
}

static void LiveReply (const DG::ModalDialog* d, const Run& run, bool ok, const std::string& message);

static void Record (Run& run, const char* state, const std::string& message)
{
	run.res.state   = state;
	run.res.message = GS::UniString (message.c_str (), CC_UTF8);
	gLast = run.res;
	gHistory.push_back (run.res);
	run.dead = true;
	if (run.arm.live) LiveReply (nullptr, run, std::string (state) == "applied", message);
	Log (std::string ("[run] ") + state + ": " + U8 (run.res.dialog) + (message.empty () ? "" : " (" + message + ")"));
}

static void SweepRuns ()
{
	for (auto it = gRuns.begin (); it != gRuns.end ();) {
		if (it->dead && !it->busy) it = gRuns.erase (it);
		else ++it;
	}
}

static bool CancelTop ()                     // the way out of a dialog or prompt nobody will answer; never confirms
{
	if (gDepth == 0 || !DGIsInModalState ()) return false;
#if defined (WINDOWS)
	std::vector<WinRec> wins = NonDGDialogs ();
	if (!wins.empty ()) {
		Log ("[run] cancelling the open prompt: " + FrontWindow (wins).title);
		CancelPrompt (FrontWindow (wins).hwnd);
		return true;
	}
#endif
	DG::ModalDialog* d = TopModal ();
	if (d == nullptr) return false;
	for (const Run& r : gRuns) if (!r.dead && r.dialogId == d->GetId () && r.depth < gDepth) return false;     // a dialog is opening over it
	Log ("[run] cancelling the open dialog: " + U8 (d->GetTitle ()));
	d->PostCloseRequest (DG::ModalDialog::Cancel);
	return true;
}

static void FailSequence ()
{
	gSequenceFailed = true;
	gArms.clear ();                                            // the steps after a failed one are void
}

static void Press (DG::ModalDialog* d, Run& run, bool accept, const char* state, const std::string& message)
{
	ClosePicker ();
	run.closing    = true;
	run.endState   = state;
	run.endMessage = message;
	run.pressed    = NowMs ();
	ScheduleTick ();                                           // to see whether it really closes
#if defined (WINDOWS)
	// Press the real OK button: some dialogs save in its click handler, and a close request alone closes them unsaved
	// while everything looks right (Renovation Filter Options, seen live 2026-12-22).
	if (accept && DGGetDialogItemType (d->GetId (), DG_OK) == DG_ITM_BUTTON && DGIsItemVisible (d->GetId (), DG_OK)) {
		const HWND ok = ItemWindow (d->GetId (), DG_OK);
		if (ok != nullptr) { ClickButton (ok); return; }
	}
#endif
	d->PostCloseRequest (accept ? DG::ModalDialog::Accept : DG::ModalDialog::Cancel);
}

static void FinishRun (DG::ModalDialog* d, Run& run, std::string problem)
{
	const std::string& press = run.arm.press;
	if (problem.empty () && gSequenceFailed) problem = "a dialog opened from this one failed";
	if (problem.empty () && press != "accept" && press != "cancel" && press != "none")
		problem = "press must be accept, cancel or none for this dialog (a button's text is for prompts; use a click field)";
	if (problem.empty () && press == "accept" && !DGIsItemEnabled (d->GetId (), DG_OK)) problem = "the OK button is disabled";
	if (run.arm.element.size () > 0 || SettingsHook::Active ())
		run.res.readBack.Push (GS::ObjectState ("elementChangeEvents", (Int32) (SettingsHook::ChangeCount () - run.hookChanges)));
	if (!problem.empty ()) {
		FailSequence ();
		Press (d, run, false, "failed", problem + ". Dialog cancelled");
	} else if (press == "none") {
		Record (run, "applied", "");
	} else {
		Press (d, run, press == "accept", "applied", "");
	}
}

// While something keeps a Run from going on: after its time is up, cancel what is open, three times at most.
static void Watchdog (Run& run)
{
	const unsigned long long now = NowMs ();
	if (run.cancels >= 3 || now - run.pressed < 2000) return;
	// After OK Archicad may work for a while (a progress window): count from the press, not from the arm.
	if (run.closing && run.cancels == 0 ? now - run.pressed < 15000 : now < run.arm.expires) return;
	if (!CancelTop ()) return;
	++run.cancels;
	run.pressed = now;
	FailSequence ();
	Log ("[run] out of time while waiting: " + U8 (run.res.dialog));
}

struct BusyGuard {                           // also resets when an exception passes
	explicit BusyGuard (Run& r) : run (r) { run.busy = true; }
	~BusyGuard () { run.busy = false; }
	Run& run;
};

static void WorkOn (DG::ModalDialog* d, Run& run);

static void RunTickInner ()
{
#if defined (WINDOWS)
	WatchPrompt ();
#endif
	SweepRuns ();
	if (gRuns.empty ()) return;
	Run& run = gRuns.back ();
	if (run.busy || run.dead) return;                            // busy: the call further down the stack goes on by itself

	DG::ModalDialog* d = TopModal ();
	if (gDepth != run.depth || d == nullptr || d->GetId () != run.dialogId) {
		Watchdog (run);                                          // something else is on top, or being built or closed
		if (run.cancels < 3) ScheduleTick ();
		return;
	}
	if (run.closing) {                                           // still open after OK or Cancel
		if (NowMs () - run.pressed > 2000 && run.cancels < 3) {
			++run.cancels;
			if (run.endState == "applied" && run.arm.press == "accept") {
				run.endState   = "failed";
				run.endMessage = "the dialog did not close on OK and was cancelled. Check the model";
			}
			FailSequence ();
			run.pressed = NowMs ();
			d->PostCloseRequest (DG::ModalDialog::Cancel);
		}
		if (run.cancels < 3) ScheduleTick ();
		return;
	}
	WorkOn (d, run);
	SweepRuns ();
}

static void NextField (Run& run)
{
	run.waiting  = false;
	run.tries    = 0;
	run.moves    = 0;
	run.asked    = 0;
	run.unfolded = false;
}

// --- Live mode: the dialog stays open and takes one command after the other ------------------------------------------
// Archicad's JSON interface is silent while a dialog is open, so commands come as a file, %TEMP%\DialogSurfer.live.json:
// {"id": 3, "fields": [...], "press": "none"|"accept"|"cancel"}. The answer goes to DialogSurfer.live.out.json: the id,
// ok, message, the dialog now on top and all its items. A dialog that opens on top is live too. A command that fails
// changes nothing further and leaves the dialog open. Only runs that were armed with live: true read the file; after a
// minute without a command the dialog is cancelled.

static const unsigned long long kLiveMs = 60000;
static Int32 gLiveId = 0;

static void LiveReply (const DG::ModalDialog* d, const Run& run, bool ok, const std::string& message)
{
	std::string readBack = "{}";
	GS::UniString json;
	if (JSON::CreateFromObjectState (GS::ObjectState ("readBack", run.res.readBack), json) == NoError) readBack = U8 (json);
	std::vector<ItemRec> recs;
	if (d != nullptr) WalkPanel (*d, 0, recs);
	const std::string out = "{\"id\":" + std::to_string (gLiveId) + ",\"ok\":" + (ok ? "true" : "false") + ",\"open\":" + (d != nullptr ? "true" : "false") +
		",\"message\":" + JsonStr (message) + ",\"dialog\":" + JsonStr (U8 (run.res.dialog)) + ",\"result\":" + readBack + ",\"items\":" + RecsToJson (recs) + "}";
	const PathStr tmp = TempPath ("DialogSurfer.live.tmp"), path = TempPath ("DialogSurfer.live.out.json");
	FILE* f = OpenShared (tmp, "wb");
	if (f == nullptr) return;
	fwrite (out.data (), 1, out.size (), f);
	fclose (f);
#if defined (WINDOWS)
	for (int i = 0; i < 10 && !MoveFileExW (tmp.c_str (), path.c_str (), MOVEFILE_REPLACE_EXISTING); ++i) {
		if (i == 9) Log ("[live] the answer could not be written: error " + std::to_string (GetLastError ()));
		Sleep (20);                                              // the reader may hold the old answer for a moment
	}
#else
	rename (tmp.c_str (), path.c_str ());
#endif
}

static bool ReadLiveCommand (GS::ObjectState& os)                // false: none yet
{
	const PathStr path = TempPath ("DialogSurfer.live.json");
	FILE* f = OpenShared (path, "rb");
	if (f == nullptr) return false;
	std::string all;
	char chunk[4096];
	size_t n;
	while ((n = fread (chunk, 1, sizeof (chunk), f)) > 0) all.append (chunk, n);
	fclose (f);
	RemoveFile (path);
	return JSON::ConvertToObjectState (GS::UniString (all.c_str (), CC_UTF8), os) == NoError;
}

static std::string ReadStep (const GS::ObjectState& os, Arm& arm, Int32 timeoutMs);

static void LiveStep (DG::ModalDialog* d, Run& run, const std::string& why)
{
	if (!run.replied) {
		if (!why.empty ()) { ClosePicker (); Log ("[live] failed: " + why); }
		run.arm.fields.clear ();
		run.next = 0;
		NextField (run);
		gSequenceFailed = false;
		run.replied = true;
		if (why.empty () && run.livePress == "accept" && !DGIsItemEnabled (d->GetId (), DG_OK)) {
			LiveReply (d, run, false, "the OK button is disabled");
		} else if (why.empty () && (run.livePress == "accept" || run.livePress == "cancel")) {
			run.arm.press = run.livePress;                       // a dialog that refuses OK must not count as applied
			Press (d, run, run.livePress == "accept", "applied", "");        // answered when it has closed
			return;
		} else LiveReply (d, run, why.empty (), why);
		run.res.readBack.Clear ();
	}
	GS::ObjectState os;
	if (ReadLiveCommand (os)) {
		Arm next;
		os.Get ("id", gLiveId);
		os.Add ("title", GS::UniString ("live"));
		if (!os.Contains ("press")) os.Add ("press", GS::UniString ("none"));
		const std::string bad = ReadStep (os, next, (Int32) kLiveMs);
		if (!bad.empty ()) { LiveReply (d, run, false, bad); }
		else {
			run.arm.fields = next.fields;
			for (Field& nf : run.arm.fields) nf.opens = false;     // a dialog it opens is live too: nothing to wait for
			run.livePress  = next.press;
			run.next       = 0;
			run.replied    = false;
			NextField (run);
		}
		for (Run& r : gRuns) if (r.arm.live) r.arm.expires = NowMs () + kLiveMs;
	} else if (NowMs () > run.arm.expires) {
		Press (d, run, false, "failed", "live mode: no command for a minute. Dialog cancelled");
		return;
	}
	ScheduleTick ();
}

static void WorkOn (DG::ModalDialog* d, Run& run)
{
	BusyGuard guard (run);
	std::string why;
	while (!run.dead && run.next < run.arm.fields.size ()) {
		if (gSequenceFailed) why = "a dialog opened from this one failed";
		else if (!run.arm.live && run.arm.expires != 0 && NowMs () > run.arm.expires) why = "out of time";
		if (!why.empty ()) break;
		const Step s = DoField (*d, run, run.arm.fields[run.next], why);
		if (run.dead) break;
		if (s == Step::Wait) { ScheduleTick (); return; }
		if (s == Step::Failed) {
			if (why.empty ()) why = "unknown problem";
			break;
		}
		++run.next;
		NextField (run);
	}
	if (run.dead) return;
	if (run.arm.live) LiveStep (d, run, why);
	else FinishRun (d, run, why);
}

static void AfterException (const char* where)
{
	Log (std::string ("[error] exception in ") + where + ": dialog cancelled");
	FailSequence ();
	if (gRuns.empty ()) return;                                  // unarmed: only reading failed, leave the dialog to the user
	for (Run& r : gRuns) {
		if (r.closing || r.dead) continue;
		r.closing    = true;
		r.endState   = "failed";
		r.endMessage = "internal error. Dialog cancelled";
		r.pressed    = NowMs ();
	}
	ScheduleTick ();
	CancelTop ();
}

// No exception may leave through a timer or an observer: Archicad would end.
template <typename F> static void Guarded (const char* where, F f)
{
	try { f (); return; } catch (...) {}
	try { AfterException (where); } catch (...) {}
}

static void RunTick () { Guarded ("RunTick", RunTickInner); }

static void StartRun (DG::ModalDialog* d, const Arm& arm)
{
	StartResult (arm, d->GetTitle (), "dg");
	gRuns.emplace_back ();
	Run& run = gRuns.back ();
	run.depth    = gDepth;
	run.dialogId = d->GetId ();
	run.arm      = arm;
	if (run.arm.expires == 0) run.arm.expires = NowMs () + 15000;      // from an arm file
	run.res      = gLast;
	run.hookChanges = SettingsHook::ChangeCount ();
	if (!arm.element.empty ()) {
		std::string problem;
		{
			BusyGuard guard (run);
			problem = SettingsHook::Apply (arm.element, run.res.readBack);
			if (!problem.empty () && !run.dead) FinishRun (d, run, problem);
		}
		if (!problem.empty ()) { SweepRuns (); return; }
	}
	RunTickInner ();
}

static void OnDialogClosed ()                                    // after gDepth went down
{
	for (Run& run : gRuns) {
		if (run.dead || run.depth <= gDepth) continue;
		const bool lastClickClosedIt = run.waiting && run.next + 1 == run.arm.fields.size () && (run.arm.fields[run.next].act == Act::Click || run.arm.fields[run.next].act == Act::Row);
		if (run.closing) Record (run, run.endState.c_str (), run.endMessage);
		else if (lastClickClosedIt && !gSequenceFailed) Record (run, "applied", "closed by its last click");
		else {
			FailSequence ();
			Record (run, "failed", "the dialog closed before every field was done");
		}
	}
	SweepRuns ();
	if (gRuns.empty ()) return;
	if (gRuns.back ().closing && gRuns.back ().cancels == 0) gRuns.back ().pressed = NowMs ();     // a prompt lay over it: its time to close starts now
	ScheduleTick ();
}

static void DropRuns ()                                          // a new modal state begins: nothing older can be open
{
	for (Run& run : gRuns) run.dead = true;
	SweepRuns ();
}

// Deep log: panels inside a dialog that the item walk cannot reach (hosted by user items or drawn by Archicad itself).
static void LogHostedPanels (const DG::ModalDialog* d, const std::vector<ItemRec>& recs)
{
#if defined (WINDOWS)
	std::vector<short> known = { d->GetId () };
	for (const ItemRec& r : recs) { known.push_back (r.panel); if (r.page != 0) known.push_back (r.page); }
	const HWND root = reinterpret_cast<HWND> (DGGetDialogWindow (d->GetId ()));
	if (root == nullptr) return;
	for (const ChildRec& k : Children (root)) {
		const short id = DGGetDialogWindowId (k.hwnd);
		if (id == 0 || std::find (known.begin (), known.end (), id) != known.end ()) continue;
		known.push_back (id);
		const short n = DGGetDialogItemCount (id);
		Log ("[deep] hosted panel " + std::to_string (id) + " win=" + k.cls + " items=" + std::to_string (n));
		for (short i = 1; i <= n; ++i)
			Log ("[deep]   " + std::to_string (id) + "/" + std::to_string (i) + " type=" + std::to_string (DGGetDialogItemType (id, i)) +
			     (DGIsItemVisible (id, i) ? "" : " [hidden]") + " text=" + U8 (DGGetItemText (id, i)));
	}
#else
	(void) d; (void) recs;
#endif
}

#if defined (WINDOWS)
static UINT_PTR gTickTimer = 0;

static VOID CALLBACK TickProc (HWND, UINT, UINT_PTR id, DWORD)
{
	KillTimer (nullptr, id);
	gTickTimer = 0;
	RunTick ();
}

static void ScheduleTick ()
{
	if (gTickTimer == 0) gTickTimer = SetTimer (nullptr, 0, (UINT) kSettleMs, TickProc);
}
#else
static bool gTickPending = false;

static void TickProc (void*)
{
	gTickPending = false;
	RunTick ();
}

static void ScheduleTick ()
{
	if (gTickPending) return;
	gTickPending = true;
	dispatch_after_f (dispatch_time (DISPATCH_TIME_NOW, kSettleMs * NSEC_PER_MSEC), dispatch_get_main_queue (), nullptr, TickProc);
}
#endif

static void ResetSequence ();

static void DropExpired ()
{
	while (!gArms.empty () && gArms.front ().expires != 0 && NowMs () > gArms.front ().expires) {
		Log ("[arm] expired, dropped: " + U8 (gArms.front ().title));
		gLast = Result ();
		gLast.state = "expired";
		gLast.title = gArms.front ().title;
		gArms.pop_front ();
	}
}

// Takes the arm that matches this dialog (JSON arms first, then the arm file), or returns false.
static bool TakeArm (const GS::UniString& title, Arm& out, bool prompt)
{
	DropExpired ();
	if (!gArms.empty ()) {
		if (!ArmMatches (gArms.front (), title, prompt)) {
			Log ("[arm] armed for another dialog: " + U8 (gArms.front ().title) + " (left untouched)");
			return false;
		}
		out = gArms.front ();
		gArms.pop_front ();
		return true;
	}
	PathStr path;
	Arm arm;
	if (!ReadArmFile (arm, path)) return false;                // not armed: read-only
	if (arm.title.IsEmpty () || !ArmMatches (arm, title, prompt) || !WildcardOk (arm)) {
		Log ("[arm] arm file is for another dialog (or a wildcard that does not cancel): " + U8 (arm.title) + " (left untouched)");
		return false;
	}
	RemoveFile (path);                                        // one shot, before acting
	ResetSequence ();
	out = arm;
	return true;
}

// --- The observer: 400 ms after a modal state begins or deepens, read the top dialog and apply an arm -----------------

static void ScheduleInspect ();
static int gInspectTries = 0;

static void RetryInspect ()
{
	if (++gInspectTries < 40) ScheduleInspect ();             // about 16 s
}

static void InspectModal (const char* when)
{
	if (gDepth == 0) return;                                  // it closed before we looked
	gDeep = FileExists (TempPath ("DialogSurfer.deep"));
	DG::ModalDialog* top = TopModal ();
	int count = 0;
	for (DG::ModalDialog* d = DG::GetFirstModalDialog (); d != nullptr; d = d->GetNextModalDialog ()) ++count;

	if (HasRunHere ()) return;                                // this dialog is already being worked on
	if (top != nullptr) {
		for (const Run& r : gRuns)
			if (!r.dead && r.dialogId == top->GetId ()) { RetryInspect (); return; }     // still the parent: the new dialog is not up yet
		try {                                                 // a problem with logging must not keep an arm from being used
			std::vector<ItemRec> recs;
			WalkPanel (*top, 0, recs);
			const std::string title = U8 (top->GetTitle ());
			Log (std::string ("[") + when + "] dialog id=" + std::to_string (top->GetId ()) + " depth=" + std::to_string (count) +
			     " items=" + std::to_string (recs.size ()) + " title=" + title);
			LogRecs (recs);
			JsonLine ("{\"kind\":\"dg\",\"title\":" + JsonStr (title) + ",\"depth\":" + std::to_string (count) + ",\"items\":" + RecsToJson (recs) + "}");
			if (gDeep) LogHostedPanels (top, recs);
		} catch (...) { Log ("[error] this dialog could not be logged"); }
		Arm arm;
		if (TakeArm (top->GetTitle (), arm, false)) StartRun (top, arm);
		else if (!gRuns.empty () && gRuns.back ().arm.live && !gRuns.back ().dead) {      // opened from a live dialog: live too
			arm = Arm ();
			arm.title   = top->GetTitle ();
			arm.live    = true;
			arm.nested  = true;
			arm.expires = NowMs () + kLiveMs;
			StartRun (top, arm);
		}
		return;
	}

	// Not a DG dialog: a prompt or a Windows file dialog.
#if defined (WINDOWS)
	std::vector<WinRec> wins = NonDGDialogs ();
	if (wins.empty ()) {
		Log (std::string ("[") + when + "] modal state, but no dialog found yet");
		if (gInspectTries == 3) EnumThreadWindows (GetCurrentThreadId (), LogThreadWindow, 0);
		RetryInspect ();
		return;
	}
	const WinRec w = FrontWindow (wins);
	if (w.cls != "#32770" && gInspectTries == 0) { RetryInspect (); return; }     // it may still be on its way into the list
	std::vector<ChildRec> kids = Children (w.hwnd);
	Log (std::string ("[") + when + "] windows dialog class=" + w.cls + " controls=" + std::to_string (kids.size ()) + " title=" + w.title);
	for (const ChildRec& k : kids) Log ("      ctrl " + std::to_string (k.id) + "  " + k.cls + "  text=" + k.text);
	JsonLine ("{\"kind\":\"windows\",\"title\":" + JsonStr (w.title) + ",\"class\":" + JsonStr (w.cls) + ",\"controls\":" + ChildrenToJson (kids) + "}");
	Arm arm;
	if (TakeArm (GS::UniString (w.title.c_str (), CC_UTF8), arm, true)) ApplyToWindows (w, arm);
#else
	Log (std::string ("[") + when + "] modal state without a DG dialog (a prompt or file dialog): not readable on macOS yet");
#endif
}

#if defined (WINDOWS)
static UINT_PTR gTimer = 0;

static VOID CALLBACK DelayedInspect (HWND, UINT, UINT_PTR id, DWORD)
{
	KillTimer (nullptr, id);
	gTimer = 0;
	Guarded ("InspectModal", [] { InspectModal ("+400ms"); });
}

static void ScheduleInspect ()
{
	if (gTimer != 0) KillTimer (nullptr, gTimer);             // each new dialog gets its full 0.4 s
	gTimer = SetTimer (nullptr, 0, 400, DelayedInspect);
}
#else
static bool gTimerPending = false;

static void DelayedInspect (void*)
{
	gTimerPending = false;
	Guarded ("InspectModal", [] { InspectModal ("+400ms"); });
}

static void ScheduleInspect ()
{
	if (gTimerPending) return;
	gTimerPending = true;
	dispatch_after_f (dispatch_time (DISPATCH_TIME_NOW, 400 * NSEC_PER_MSEC), dispatch_get_main_queue (), nullptr, DelayedInspect);
}
#endif

static void StopTimers ()
{
#if defined (WINDOWS)
	if (gTimer != 0)     KillTimer (nullptr, gTimer);
	if (gTickTimer != 0) KillTimer (nullptr, gTickTimer);
	gTimer = gTickTimer = 0;
#endif
}

static void LogDepth (const char* what)
{
	int dialogs = 0;
	for (DG::ModalDialog* d = DG::GetFirstModalDialog (); d != nullptr; d = d->GetNextModalDialog ()) ++dialogs;
	Log (std::string (what) + " depth=" + std::to_string (gDepth) + " dialogs=" + std::to_string (dialogs));
}

class SurferObserver : public DG::ApplicationObserver {
protected:
	// Archicad sends Begin then Increased for the first dialog, Increased for a nested one; End then Decreased at the last.
	void ModalStateBegin () override     { Guarded ("Begin", [] { LogDepth ("ModalStateBegin"); if (DG::GetFirstModalDialog () == nullptr) { gDepth = 0; DropRuns (); } gInspectTries = 0; ScheduleInspect (); }); }
	void ModalStateIncreased () override { Guarded ("Increased", [] { ++gDepth; LogDepth ("ModalStateIncreased"); gInspectTries = 0; ScheduleInspect (); }); }
	void ModalStateDecreased () override
	{
		Guarded ("Decreased", [] {
			if (gDepth > 0) --gDepth;
			LogDepth ("ModalStateDecreased");
			OnDialogClosed ();
			if (gDepth > 0 && !gArms.empty () && !HasRunHere ()) { gInspectTries = 0; ScheduleInspect (); }    // an alert lay over the armed dialog
		});
	}
	void ModalStateEnd () override       { Guarded ("End", [] { Log ("ModalStateEnd"); }); }
};

static SurferObserver* gObserver = nullptr;

// --- JSON commands ----------------------------------------------------------------------------------------------------

static GS::ObjectState Failed (const std::string& message)
{
	return GS::ObjectState ("succeeded", false, "error", GS::UniString (message.c_str (), CC_UTF8));
}

// A misspelled key must not turn into "do nothing, then press OK".
static std::string UnknownKey (const GS::ObjectState& os, const std::vector<std::string>& known)
{
	std::string bad;
	os.EnumerateFields ([&] (const GS::String& name) {
		const std::string n = name.ToCStr ();
		if (bad.empty () && std::find (known.begin (), known.end (), n) == known.end ()) bad = n;
	});
	return bad.empty () ? bad : "unknown key: " + bad;
}

// One step: {"title": "...", "fields": [{"panel": 20452, "item": 18, "text"|"long"|"real": ...}], "press": "accept"}
static std::string ReadStep (const GS::ObjectState& os, Arm& arm, Int32 timeoutMs)
{
	const std::string unknown = UnknownKey (os, { "title", "fields", "press", "steps", "timeoutMs", "nested", "live", "id", "element", "commandId", "developerId", "productId" });
	if (!unknown.empty ()) return unknown;
	if (!os.Get ("title", arm.title) || arm.title.IsEmpty ()) return "every step needs a title";
	GS::UniString press ("accept");
	if (os.Contains ("press") && !os.Get ("press", press)) return "press must be text";
	if (os.Contains ("nested") && !os.Get ("nested", arm.nested)) return "nested must be true or false";
	if (os.Contains ("live") && !os.Get ("live", arm.live)) return "live must be true or false";
	arm.press = U8 (press);
	GS::Array<GS::ObjectState> fields;
	if (os.Contains ("fields") && !os.Get ("fields", fields)) return "fields must be a list of objects";
	{
		for (const GS::ObjectState& fo : fields) {
			Field f;
			Int32 panel = 0, item = 0;
			GS::UniString str;
			Int32 num = 0;
			bool on = false;
			// A key that is there but has the wrong type is an error: never a silent 0 or empty text.
			std::string bad = UnknownKey (fo, { "panel", "item", "find", "nth", "text", "long", "real", "click", "opens", "check", "type", "row", "rowIndex", "choose", "chooseIndex" });
			if (!bad.empty ()) return bad;
			auto text = [&] (const char* k) { if (!fo.Contains (k)) return false; if (!fo.Get (k, str)) bad = k; return true; };
			auto whole = [&] (const char* k) { if (!fo.Contains (k)) return false; if (!fo.Get (k, num)) bad = k; return true; };
			auto flag = [&] (const char* k) { if (!fo.Contains (k)) return false; if (!fo.Get (k, on)) bad = k; return true; };
			if (whole ("panel")) panel = num;
			if (whole ("item"))  item = num;
			if (whole ("nth"))   f.nth = (int) num;
			if (text ("find"))   f.find = U8 (str);
			if (item <= 0 && f.find.empty ()) return "every field needs an item or a find";
			f.panel = (short) panel;
			f.item  = (short) item;
			if (flag ("click")) {
				if (!on && bad.empty ()) return "click must be true";
				f.act = Act::Click;
				if (flag ("opens")) f.opens = on;
			}
			else if (flag ("check"))        { f.act = Act::Check; f.longVal = on ? 1 : 0; }
			else if (text ("type"))         { f.act = Act::Type; f.text = str; }
			else if (text ("row"))          { f.act = Act::Row; f.text = str; if (str.IsEmpty ()) return "row is empty"; }
			else if (whole ("rowIndex"))    { f.act = Act::Row; f.longVal = num; }
			else if (text ("choose"))       { f.act = Act::Choose; f.text = str; if (str.IsEmpty ()) return "choose is empty"; }
			else if (whole ("chooseIndex")) { f.act = Act::Choose; f.longVal = num; }
			else if (text ("text"))         { f.kind = FieldKind::Text; f.text = str; }
			else if (whole ("long"))        { f.kind = FieldKind::Long; f.longVal = num; }
			else if (fo.Contains ("real")) {
				f.kind = FieldKind::Real;
				if (!fo.Get ("real", f.realVal)) { if (fo.Get ("real", num)) f.realVal = num; else bad = "real"; }
			}
			else return "every field needs one of text, long, real, click, check, type, row, rowIndex, choose, chooseIndex";
			if (!bad.empty ()) return "wrong type of value for " + bad;
			arm.fields.push_back (f);
		}
	}
	GS::Array<GS::ObjectState> element;
	if (os.Contains ("element") && !os.Get ("element", element)) return "element must be a list of objects";
	if (!element.IsEmpty () && arm.nested) return "element works only in the first step";
	{
		for (const GS::ObjectState& eo : element) {
			SettingsHook::Write w;
			GS::UniString name;
			Int32 num = 0;
			bool on = false;
			if (!eo.Get ("field", name)) return "every element entry needs a field name";
			w.name = U8 (name);
			if (eo.Get ("real", w.value)) {}
			else if (eo.Get ("real", num)) w.value = num;
			else if (eo.Get ("long", num)) w.value = num;
			else if (eo.Get ("bool", on))  w.value = on ? 1.0 : 0.0;
			else return "every element entry needs one of real, long or bool";
			arm.element.push_back (w);
		}
	}
	if (!WildcardOk (arm)) return "title \"*\" (any dialog) is allowed only with press \"cancel\" and no fields, or in a nested step";
	arm.expires = NowMs () + (unsigned long long) (timeoutMs > 0 ? timeoutMs : 15000);
	return std::string ();
}

static std::string ArmFromParameters (const GS::ObjectState& parameters, std::vector<Arm>& arms)
{
	Int32 timeoutMs = 15000;
	if (!gRuns.empty () && DGIsInModalState ()) return "Dialog Surfer is still working on a dialog";
	DropRuns ();
	if (parameters.Contains ("timeoutMs") && !parameters.Get ("timeoutMs", timeoutMs)) return "timeoutMs must be a whole number";
	GS::Array<GS::ObjectState> steps;
	if (parameters.Contains ("steps")) {
		if (!parameters.Get ("steps", steps)) return "steps must be a list of objects";
		for (const GS::ObjectState& s : steps) {
			Arm a;
			std::string err = ReadStep (s, a, timeoutMs);
			if (!err.empty ()) return err;
			arms.push_back (a);
		}
		if (arms.empty ()) return "steps is empty";
	} else {
		Arm a;
		std::string err = ReadStep (parameters, a, timeoutMs);
		if (!err.empty ()) return err;
		arms.push_back (a);
	}
	if (arms.front ().nested) return "the first step cannot be nested";
	return std::string ();
}

static void SetArms (const std::vector<Arm>& arms)
{
	gArms.clear ();
	gLiveId = 0;
	RemoveFile (TempPath ("DialogSurfer.live.json"));
	RemoveFile (TempPath ("DialogSurfer.live.out.json"));
	gHistory.clear ();
	gSequenceFailed = false;
	for (const Arm& a : arms) gArms.push_back (a);
	gLast = Result ();
	gLast.state = "armed";
	gLast.title = arms.front ().title;
}

static const char* kStepSchema = R"(
	"title":     { "type": "string", "description": "The exact title of the dialog. Any other dialog is left untouched. \"*\" = any dialog, only with press \"cancel\" and no fields." },
	"fields":    { "type": "array", "items": { "type": "object", "properties": {
	                 "panel": { "type": "integer", "description": "The panel (tab page) id the log shows; 0 or missing = the dialog itself. Windows dialogs: 0, item = control id." },
	                 "item":  { "type": "integer" },
	                 "text":  { "type": "string" },
	                 "long":  { "type": "integer", "description": "Value of a check box, pop-up, radio button, integer edit or picker." },
	                 "real":  { "type": "number",  "description": "Value of a length, angle or other number edit, in internal units." },
	                 "find":  { "type": "string",  "description": "Instead of panel and item: the item's label or text (case and a trailing colon ignored), or class:<part of its class name>, e.g. class:TextEdit." },
	                 "nth":   { "type": "integer", "description": "With find: which match, from 1. Without it there must be exactly one match." },
	                 "click": { "type": "boolean", "description": "Really click the item (buttons, icon buttons)." },
	                 "opens": { "type": "boolean", "description": "With click: the click opens a dialog, handled by the next step (nested: true). The rest of this step waits until it has closed." },
	                 "check": { "type": "boolean", "description": "Click a check box or radio button until it has this state." },
	                 "type":  { "type": "string",  "description": "Type into an edit as a person would (the dialog is told about the change)." },
	                 "row":   { "type": "string",  "description": "Click the list or tree row with this text (any column)." },
	                 "rowIndex": { "type": "integer", "description": "Click this list row, from 1." },
	                 "choose": { "type": "string", "description": "Pick the entry with this text in a pop-up or picker." },
	                 "chooseIndex": { "type": "integer", "description": "Pick this entry of a pop-up or picker, or this cell of an icon strip, from 1." } } } },
	"element":   { "type": "array", "description": "Tool settings dialogs only: fields of the element the dialog is editing, e.g. {field: sequence, long: 9}. For most uses Tapir's SetElementFields is simpler, as it needs no dialog.", "items": { "type": "object", "properties": {
	                 "field": { "type": "string" }, "long": { "type": "integer" }, "real": { "type": "number" }, "bool": { "type": "boolean" } }, "required": ["field"] } },
	"live":      { "type": "boolean", "description": "Keep the dialog open after the fields and take further commands from %TEMP%\\DialogSurfer.live.json (see dialog_surfer.py, class Live)." },
	"nested":    { "type": "boolean", "description": "In steps: this dialog is opened by a click in the step before. Its title may then be \"*\"." },
	"press":     { "type": "string", "description": "accept (default), cancel, none, or the text of a button (Windows dialogs and prompts)." },
	"steps":     { "type": "array", "description": "Instead of title/fields/press: one step per dialog, in the order the dialogs open (a dialog opened from a dialog).", "items": { "type": "object" } },
	"timeoutMs": { "type": "integer", "description": "An arm not used within this time is dropped. Default 15000." }
)";

class SurferCommand : public API_AddOnCommand {
public:
	GS::String GetNamespace () const override { return kNamespace; }
	GS::Optional<GS::UniString> GetSchemaDefinitions () const override { return GS::NoValue; }
	GS::Optional<GS::UniString> GetResponseSchema () const override { return GS::UniString (R"({ "type": "object" })"); }
	API_AddOnCommandExecutionPolicy GetExecutionPolicy () const override { return API_AddOnCommandExecutionPolicy::ScheduleForExecutionOnMainThread; }
	bool IsProcessWindowVisible () const override { return false; }
	void OnResponseValidationFailed (const GS::ObjectState&) const override {}
};

// Arms Dialog Surfer, then runs a menu command that opens the dialog. Returns at once; the dialog is filled and closed
// about 0.4 s after it opens. Check with GetLastResult once Archicad answers again.
class RunDialogCommand : public SurferCommand {
public:
	GS::String GetName () const override { return "RunDialogCommand"; }
	GS::Optional<GS::UniString> GetInputParametersSchema () const override
	{
		return GS::UniString (GS::UniString (R"({ "type": "object", "properties": {
			"commandId":   { "type": "integer", "description": "The menu command id, e.g. 19461 New 3D Document. MCP search_app_commands shows it as <commandId>-<developerId>-<productId>." },
			"developerId": { "type": "integer", "description": "0 for Archicad's own commands." },
			"productId":   { "type": "integer", "description": "0 for Archicad's own commands." },)") + kStepSchema + R"(}, "required": ["commandId"] })");
	}
	GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl&) const override
	{
		// Many add-on ids are above 2147483647: too big for an Int32, which then silently stayed 0.
		bool idsOk = true;
		auto id = [&] (const char* key) -> ULong {
			Int64 whole = 0;
			UInt32 whole32 = 0;
			double real = 0.0;
			if (!parameters.Contains (key)) return 0;
			if (parameters.Get (key, whole)) {}
			else if (parameters.Get (key, whole32)) whole = whole32;
			else if (parameters.Get (key, real)) whole = (Int64) real;
			else idsOk = false;
			if (whole < 0 || whole > 4294967295LL) idsOk = false;
			return (ULong) whole;
		};
		const ULong commandId = id ("commandId"), developerId = id ("developerId"), productId = id ("productId");
		if (!idsOk || commandId == 0) return Failed ("commandId is required; ids are whole numbers from 0 to 4294967295");
		std::vector<Arm> arms;
		std::string err = ArmFromParameters (parameters, arms);
		if (!err.empty ()) return Failed (err);
		if (DGIsInModalState ()) return Failed ("a dialog is already open");

		DG::Command command ((ULong) commandId, (ULong) developerId, (ULong) productId);
		DG::CommandDescriptor* const* descriptor = DG::CommandDescriptor::GetCommandTable ().GetPtr (command);
		if (descriptor == nullptr || *descriptor == nullptr) return Failed ("Archicad has no command with this id");
		if (!(*descriptor)->IsEnabled ()) return Failed ("the command is not enabled now (e.g. it needs a selection or another window)");

		SetArms (arms);
		DG::Application* app = DG::Application::GetInstance ();
		if (app == nullptr || !app->PostCommandMessage (command)) {
			gArms.clear ();
			gLast.state = "refused";
			return Failed ("Archicad did not take the command");
		}
		Log ("[json] RunDialogCommand " + std::to_string (commandId) + " posted, armed for: " + U8 (arms.front ().title));
		return GS::ObjectState ("succeeded", true, "armedSteps", (Int32) arms.size ());
	}
};

// Arms Dialog Surfer for a dialog that something else opens (a menu command posted by another add-on, the user).
class ArmCommand : public SurferCommand {
public:
	GS::String GetName () const override { return "Arm"; }
	GS::Optional<GS::UniString> GetInputParametersSchema () const override
	{
		return GS::UniString (GS::UniString ("{ \"type\": \"object\", \"properties\": {") + kStepSchema + "} }");
	}
	GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl&) const override
	{
		std::vector<Arm> arms;
		std::string err = ArmFromParameters (parameters, arms);
		if (!err.empty ()) return Failed (err);
		SetArms (arms);
		Log ("[json] Arm, armed for: " + U8 (arms.front ().title));
		return GS::ObjectState ("succeeded", true, "armedSteps", (Int32) arms.size ());
	}
};

// What happened to the last arm: idle | armed | applied | expired | refused, with the read-back of every field.
class GetLastResultCommand : public SurferCommand {
public:
	GS::String GetName () const override { return "GetLastResult"; }
	GS::Optional<GS::UniString> GetInputParametersSchema () const override { return GS::NoValue; }
	GS::ObjectState Execute (const GS::ObjectState&, GS::ProcessControl&) const override
	{
		DropExpired ();
		GS::ObjectState os ("state", gLast.state, "title", gLast.title, "dialog", gLast.dialog, "kind", gLast.kind,
		                    "press", gLast.press, "message", gLast.message, "pendingSteps", (Int32) gArms.size ());
		auto add = os.AddList<GS::ObjectState> ("readBack");
		for (const GS::ObjectState& rb : gLast.readBack) add (rb);
		auto done = os.AddList<GS::ObjectState> ("dialogs");
		for (const Result& r : gHistory)
			done (GS::ObjectState ("dialog", r.dialog, "state", r.state, "message", r.message, "readBack", r.readBack));
		return os;
	}
};

static GS::ObjectState RecsToObjectState (const std::vector<ItemRec>& recs)
{
	// The JSON form is already built for the jsonl file; hand it over as text to keep one format.
	return GS::ObjectState ("itemsJson", GS::UniString (RecsToJson (recs).c_str (), CC_UTF8), "itemCount", (Int32) recs.size ());
}

// Reads the palettes (Info Box, Navigator, Organizer ...) and modeless dialogs that are open now.
class ReadOpenWindowsCommand : public SurferCommand {
public:
	GS::String GetName () const override { return "ReadOpenWindows"; }
	GS::Optional<GS::UniString> GetInputParametersSchema () const override
	{
		return GS::UniString (R"({ "type": "object", "properties": {
			"title": { "type": "string", "description": "Only the palette or dialog with this exact title. Default: all of them." } } })");
	}
	GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl&) const override
	{
		GS::UniString only;
		parameters.Get ("title", only);
		GS::ObjectState os;
		auto pal = os.AddList<GS::ObjectState> ("palettes");
		for (DG::Palette* p = DG::GetFirstPalette (); p != nullptr; p = p->GetNextPalette ()) {
			if (!only.IsEmpty () && p->GetTitle () != only) continue;
			std::vector<ItemRec> recs;
			WalkPanel (*p, 0, recs);
			GS::ObjectState po = RecsToObjectState (recs);
			po.Add ("title", p->GetTitle ());
			po.Add ("visible", p->IsVisible ());
			pal (po);
		}
		auto mod = os.AddList<GS::ObjectState> ("modelessDialogs");
		for (DG::ModelessDialog* m = DG::GetFirstModelessDialog (); m != nullptr; m = m->GetNextModelessDialog ()) {
			if (!only.IsEmpty () && m->GetTitle () != only) continue;
			std::vector<ItemRec> recs;
			WalkPanel (*m, 0, recs);
			GS::ObjectState mo = RecsToObjectState (recs);
			mo.Add ("title", m->GetTitle ());
			mo.Add ("visible", m->IsVisible ());
			mod (mo);
		}
		return os;
	}
};

class GetVersionCommand : public SurferCommand {
public:
	GS::String GetName () const override { return "GetVersion"; }
	GS::Optional<GS::UniString> GetInputParametersSchema () const override { return GS::NoValue; }
	API_AddOnCommandExecutionPolicy GetExecutionPolicy () const override { return API_AddOnCommandExecutionPolicy::InstantExecutionOnParallelThread; }
	GS::ObjectState Execute (const GS::ObjectState&, GS::ProcessControl&) const override
	{
		return GS::ObjectState ("version", GS::UniString (kVersion), "observerAttached", gObserver != nullptr,
		                        "dialogsJsonl", PathToUni (TempPath ("DialogSurfer.dialogs.jsonl")));
	}
};

// --- Add-on entry points ----------------------------------------------------------------------------------------------

API_AddonType CheckEnvironment (API_EnvirParams* envir)
{
	RSGetIndString (&envir->addOnInfo.name,        32000, 1, ACAPI_GetOwnResModule ());
	RSGetIndString (&envir->addOnInfo.description, 32000, 2, ACAPI_GetOwnResModule ());
	return APIAddon_Preload;
}

GSErrCode RegisterInterface (void)
{
	if (!FileExists (TempPath ("DialogSurfer.nohook"))) SettingsHook::RegisterAll ();
	return NoError;
}

GSErrCode Initialize (void)
{
	gLog  = OpenShared (TempPath ("DialogSurfer.log"), "ab");
	gJson = OpenShared (TempPath ("DialogSurfer.dialogs.jsonl"), "ab");
	Log (std::string ("---- Dialog Surfer ") + kVersion + " loaded");

	ACAPI_AddOnAddOnCommunication_InstallAddOnCommandHandler (GS::NewOwned<RunDialogCommand> ());
	ACAPI_AddOnAddOnCommunication_InstallAddOnCommandHandler (GS::NewOwned<ArmCommand> ());
	ACAPI_AddOnAddOnCommunication_InstallAddOnCommandHandler (GS::NewOwned<GetLastResultCommand> ());
	ACAPI_AddOnAddOnCommunication_InstallAddOnCommandHandler (GS::NewOwned<ReadOpenWindowsCommand> ());
	ACAPI_AddOnAddOnCommunication_InstallAddOnCommandHandler (GS::NewOwned<GetVersionCommand> ());

	DG::Application* app = DG::Application::GetInstance ();
	if (app == nullptr) {
		Log ("DG::Application::GetInstance returned null: observer not attached");
		return NoError;
	}
	gObserver = new SurferObserver ();
	app->Attach (*gObserver);
	ACAPI_KeepInMemory (true);
	SettingsHook::InstallAll ([] (const std::string& t) { Log (t); });
	Log ("observer attached, JSON commands installed (namespace DialogSurfer)");
	return NoError;
}

GSErrCode FreeData (void)
{
	StopTimers ();
	if (gObserver != nullptr) {
		DG::Application* app = DG::Application::GetInstance ();
		if (app != nullptr) app->Detach (*gObserver);
		delete gObserver;
		gObserver = nullptr;
	}
	Log ("---- Dialog Surfer unloaded");
	if (gLog != nullptr)  fclose (gLog);
	if (gJson != nullptr) fclose (gJson);
	gLog = gJson = nullptr;
	return NoError;
}
