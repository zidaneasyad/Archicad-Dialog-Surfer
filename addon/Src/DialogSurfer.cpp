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
#include "DGTabControl.hpp"
#include "DGTabPage.hpp"
#include "UC.h"
#include "UCRollDown.hpp"
#include "UCPopup.hpp"

#include <cstdio>
#include <chrono>
#include <ctime>
#if defined (WINDOWS)
#include <share.h>
#else
#include <cstdlib>
#include <cxxabi.h>
#include <dispatch/dispatch.h>
#endif
#include <typeinfo>
#include <cstring>
#include <string>
#include <vector>
#include <deque>

static const char* kVersion   = "0.3.0";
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
		if (first != 0) stack.push_back ({ first, 0 });
		while (!stack.empty () && r.rows.size () < kMaxRows) {
			Frame f = stack.back ();
			stack.pop_back ();
			r.rows.push_back (std::string (f.depth, '.') + U8 (DGTreeViewGetItemText (panelId, itemId, f.node)));
			Int32 next  = DGTreeViewGetItem (panelId, itemId, f.node, DG_TVG_NEXT);
			Int32 child = DGTreeViewGetItem (panelId, itemId, f.node, DG_TVG_CHILD);
			if (next != 0)  stack.push_back ({ next, f.depth });
			if (child != 0) stack.push_back ({ child, f.depth + 1 });
		}
	} else if (cls.find ("PopupControl") != std::string::npos || cls.find ("UC::Popup") != std::string::npos) {
		// UC popups: the selected entry's text is the useful part.
		r.rows.clear ();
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

static void WalkPanel (const DG::Panel& panel, int depth, std::vector<ItemRec>& recs)
{
	const short panelId = panel.GetId ();
	const short items   = panel.GetItemCount ();
	const size_t from   = recs.size ();
	std::vector<std::pair<DG::TabControl*, size_t>> tabs;
	for (short i = 0; i < items; ++i) {
		DG::Item* item = panel.GetItem (i);
		if (item == nullptr) continue;
		ItemRec r;
		r.panel   = panelId;
		r.item    = item->GetId ();
		r.depth   = depth;
		r.cls     = ClassName (typeid (*item));
		r.text    = U8 (DGGetItemText (panelId, r.item));
		r.visible = item->IsVisible ();
		DG::Rect rect = item->GetRect ();
		r.left = (short) rect.GetLeft (); r.top = (short) rect.GetTop (); r.right = (short) rect.GetRight (); r.bottom = (short) rect.GetBottom ();
		if (r.cls.find ("UC257") != std::string::npos) r.picker = PickerName (UC257GetType (panelId, r.item));
		if (ValueKind (r.cls)) { r.hasVal = true; r.val = (long) DGGetItemValLong (panelId, r.item); }
		if (UC::RollDown* rd = dynamic_cast<UC::RollDown*> (item)) r.expanded = rd->IsExpanded () ? 1 : 0;
		if (UC::Popup* pp = dynamic_cast<UC::Popup*> (item)) {
			r.hasVal = true;
			r.val = (long) pp->GetSelectedItem ();
			if (r.text.empty () && pp->GetSelectedItem () > 0) r.text = U8 (pp->GetItemText (pp->GetSelectedItem ()));
		}
		ReadRows (panelId, r.item, r.cls, r);
		recs.push_back (r);
		if (DG::TabControl* tab = dynamic_cast<DG::TabControl*> (item)) tabs.push_back ({ tab, recs.size () - 1 });
	}
	PairLabels (recs, from);
	if (depth >= 6) return;
	for (auto& tp : tabs) {
		for (short t = 1; t <= tp.first->GetItemCount (); ++t) {
			DG::TabPage* page = tp.first->GetTabPage (t);
			if (page == nullptr) continue;
			recs[tp.second].page = page->GetId ();
			WalkPanel (*page, depth + 1, recs);
		}
	}
}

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
	wchar_t buf[512];
	GetWindowTextW (h, buf, 512);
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
	std::string cls = WinClass (h);
	if (cls == "DGModalDlgClass" || cls.find ("Tooltip") != std::string::npos || cls.find ("tooltips") != std::string::npos) return TRUE;
	out->push_back ({ h, cls, WinText (h) });
	return TRUE;
}

// The enabled, owned, visible windows of Archicad's main thread that are not DG dialogs: prompts and file dialogs.
static std::vector<WinRec> NonDGDialogs ()
{
	std::vector<WinRec> out;
	EnumThreadWindows (GetCurrentThreadId (), CollectThreadWindow, reinterpret_cast<LPARAM> (&out));
	return out;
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

struct Field {
	short         panel = 0;      // 0 = the dialog itself (Windows dialogs: always 0, item = control id)
	short         item  = 0;
	FieldKind     kind  = FieldKind::Text;
	GS::UniString text;
	Int32         longVal = 0;
	double        realVal = 0.0;
};

struct Arm {
	GS::UniString      title;               // exact, or "*" (any dialog; cancel only, no fields)
	std::vector<Field> fields;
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

static bool ArmMatches (const Arm& arm, const GS::UniString& title)
{
	return arm.title == "*" || arm.title == title;
}

static bool WildcardOk (const Arm& arm)
{
	return arm.title != "*" || (arm.fields.empty () && arm.press == "cancel");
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

static const DG::Panel* FindPanel (const DG::Panel& panel, short panelId, int depth = 0)
{
	if (panel.GetId () == panelId) return &panel;
	if (depth >= 6) return nullptr;
	const short items = panel.GetItemCount ();
	for (short i = 0; i < items; ++i) {
		DG::TabControl* tab = dynamic_cast<DG::TabControl*> (panel.GetItem (i));
		if (tab == nullptr) continue;
		for (short t = 1; t <= tab->GetItemCount (); ++t) {
			DG::TabPage* page = tab->GetTabPage (t);
			if (page == nullptr) continue;
			const DG::Panel* found = FindPanel (*page, panelId, depth + 1);
			if (found != nullptr) return found;
		}
	}
	return nullptr;
}

static void StartResult (const Arm& arm, const GS::UniString& dialog, const char* kind)
{
	gLast = Result ();
	gLast.title  = arm.title;
	gLast.dialog = dialog;
	gLast.kind   = kind;
	gLast.press  = GS::UniString (arm.press.c_str (), CC_UTF8);
}

static void ApplyToDG (DG::ModalDialog* d, const Arm& arm)
{
	StartResult (arm, d->GetTitle (), "dg");
	for (const Field& f : arm.fields) {
		short panelId = d->GetId ();
		if (f.panel != 0) {
			const DG::Panel* p = FindPanel (*d, f.panel);
			if (p == nullptr) {
				Log ("[arm] panel " + std::to_string (f.panel) + " not found: item " + std::to_string (f.item) + " left untouched");
				gLast.readBack.Push (GS::ObjectState ("panel", (Int32) f.panel, "item", (Int32) f.item, "error", GS::UniString ("panel not found")));
				continue;
			}
			panelId = p->GetId ();
		}
		GS::ObjectState rb ("panel", (Int32) f.panel, "item", (Int32) f.item);
		const std::string at = std::to_string (f.panel) + "/" + std::to_string (f.item);
		switch (f.kind) {
			case FieldKind::Text:
				DGSetItemText (panelId, f.item, f.text);
				rb.Add ("text", DGGetItemText (panelId, f.item));
				Log ("[arm] set " + at + " -> read back: " + U8 (DGGetItemText (panelId, f.item)));
				break;
			case FieldKind::Long:
				DGSetItemValLong (panelId, f.item, f.longVal);
				rb.Add ("long", (Int32) DGGetItemValLong (panelId, f.item));
				Log ("[arm] long " + at + "=" + std::to_string (f.longVal) + " -> read back: " + std::to_string (DGGetItemValLong (panelId, f.item)));
				break;
			case FieldKind::Real:
				DGSetItemValDouble (panelId, f.item, f.realVal);
				rb.Add ("real", DGGetItemValDouble (panelId, f.item));
				Log ("[arm] real " + at + "=" + std::to_string (f.realVal) + " -> read back: " + std::to_string (DGGetItemValDouble (panelId, f.item)));
				break;
		}
		gLast.readBack.Push (rb);
	}
	gLast.state = "applied";
	if (arm.press == "accept")      { Log ("[arm] PostCloseRequest(Accept)"); d->PostCloseRequest (DG::ModalDialog::Accept); }
	else if (arm.press == "cancel") { Log ("[arm] PostCloseRequest(Cancel)"); d->PostCloseRequest (DG::ModalDialog::Cancel); }
	else if (arm.press == "none")   { Log ("[arm] no press"); }
	else {
		Log ("[arm] press by button text is for Windows dialogs only; DG dialog left open: " + arm.press);
		gLast.message = "press by button text is for Windows dialogs only";
	}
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

static void ApplyToWindows (const WinRec& w, const Arm& arm)
{
	StartResult (arm, GS::UniString (w.title.c_str (), CC_UTF8), "windows");
	std::vector<ChildRec> kids = Children (w.hwnd);
	for (const Field& f : arm.fields) {
		GS::ObjectState rb ("panel", (Int32) 0, "item", (Int32) f.item);
		HWND c = FindChildById (kids, f.item);
		if (c == nullptr || f.kind != FieldKind::Text) {
			rb.Add ("error", GS::UniString (c == nullptr ? "control not found" : "Windows dialogs take text only"));
			gLast.readBack.Push (rb);
			continue;
		}
		SendMessageW (c, WM_SETTEXT, 0, (LPARAM) f.text.ToUStr ().Get ());
		rb.Add ("text", GS::UniString (WinText (c).c_str (), CC_UTF8));
		Log ("[arm] win set " + std::to_string (f.item) + " -> read back: " + WinText (c));
		gLast.readBack.Push (rb);
	}
	gLast.state = "applied";
	if (arm.press == "none") { Log ("[arm] no press"); return; }

	HWND button = nullptr;
	if (arm.press == "accept") {
		button = FindChildById (kids, IDOK);
		if (button == nullptr)
			for (const ChildRec& k : kids)
				if (k.cls == "Button" && (GetWindowLongW (k.hwnd, GWL_STYLE) & BS_DEFPUSHBUTTON)) { button = k.hwnd; break; }
	} else if (arm.press == "cancel") {
		button = FindChildById (kids, IDCANCEL);
	} else {
		for (const ChildRec& k : kids)
			if (k.cls == "Button" && StripAmp (k.text) == StripAmp (arm.press)) { button = k.hwnd; break; }
	}
	if (button != nullptr) {
		Log ("[arm] win click: " + WinText (button));
		ClickButton (button);
	} else if (arm.press == "cancel") {
		Log ("[arm] win: no Cancel button, WM_CLOSE");
		PostMessageW (w.hwnd, WM_CLOSE, 0, 0);
	} else {
		Log ("[arm] win: button not found, dialog left open: " + arm.press);
		gLast.message = "button not found";
	}
}

#endif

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
static bool TakeArm (const GS::UniString& title, Arm& out)
{
	DropExpired ();
	if (!gArms.empty ()) {
		if (!ArmMatches (gArms.front (), title)) {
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
	if (arm.title.IsEmpty () || !ArmMatches (arm, title) || !WildcardOk (arm)) {
		Log ("[arm] arm file is for another dialog (or a wildcard that does not cancel): " + U8 (arm.title) + " (left untouched)");
		return false;
	}
	RemoveFile (path);                                        // one shot, before acting
	out = arm;
	return true;
}

// --- The observer: 400 ms after a modal state begins or deepens, read the top dialog and apply an arm -----------------

static void InspectModal (const char* when)
{
	DG::ModalDialog* top = nullptr;
	int count = 0;
	for (DG::ModalDialog* d = DG::GetFirstModalDialog (); d != nullptr; d = d->GetNextModalDialog (), ++count) top = d;

	if (top != nullptr) {
		std::vector<ItemRec> recs;
		WalkPanel (*top, 0, recs);
		const std::string title = U8 (top->GetTitle ());
		Log (std::string ("[") + when + "] dialog id=" + std::to_string (top->GetId ()) + " depth=" + std::to_string (count) +
		     " items=" + std::to_string (recs.size ()) + " title=" + title);
		LogRecs (recs);
		JsonLine ("{\"kind\":\"dg\",\"title\":" + JsonStr (title) + ",\"depth\":" + std::to_string (count) + ",\"items\":" + RecsToJson (recs) + "}");
		Arm arm;
		if (TakeArm (top->GetTitle (), arm)) ApplyToDG (top, arm);
		return;
	}

	// Not a DG dialog: a prompt or a Windows file dialog.
#if defined (WINDOWS)
	std::vector<WinRec> wins = NonDGDialogs ();
	if (wins.empty ()) {
		Log (std::string ("[") + when + "] modal state, but no dialog found");
		return;
	}
	const WinRec& w = wins.back ();
	std::vector<ChildRec> kids = Children (w.hwnd);
	Log (std::string ("[") + when + "] windows dialog class=" + w.cls + " controls=" + std::to_string (kids.size ()) + " title=" + w.title);
	for (const ChildRec& k : kids) Log ("      ctrl " + std::to_string (k.id) + "  " + k.cls + "  text=" + k.text);
	JsonLine ("{\"kind\":\"windows\",\"title\":" + JsonStr (w.title) + ",\"class\":" + JsonStr (w.cls) + ",\"controls\":" + ChildrenToJson (kids) + "}");
	Arm arm;
	if (TakeArm (GS::UniString (w.title.c_str (), CC_UTF8), arm)) ApplyToWindows (w, arm);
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
	InspectModal ("+400ms");
}

static void ScheduleInspect ()
{
	if (gTimer == 0) gTimer = SetTimer (nullptr, 0, 400, DelayedInspect);
}
#else
static bool gTimerPending = false;

static void DelayedInspect (void*)
{
	gTimerPending = false;
	InspectModal ("+400ms");
}

static void ScheduleInspect ()
{
	if (gTimerPending) return;
	gTimerPending = true;
	dispatch_after_f (dispatch_time (DISPATCH_TIME_NOW, 400 * NSEC_PER_MSEC), dispatch_get_main_queue (), nullptr, DelayedInspect);
}
#endif

class SurferObserver : public DG::ApplicationObserver {
protected:
	void ModalStateBegin () override     { Log ("ModalStateBegin");     ScheduleInspect (); }
	void ModalStateIncreased () override { Log ("ModalStateIncreased"); ScheduleInspect (); }
	void ModalStateDecreased () override { Log ("ModalStateDecreased"); }
	void ModalStateEnd () override       { Log ("ModalStateEnd"); }
};

static SurferObserver* gObserver = nullptr;

// --- JSON commands ----------------------------------------------------------------------------------------------------

static GS::ObjectState Failed (const std::string& message)
{
	return GS::ObjectState ("succeeded", false, "error", GS::UniString (message.c_str (), CC_UTF8));
}

// One step: {"title": "...", "fields": [{"panel": 20452, "item": 18, "text"|"long"|"real": ...}], "press": "accept"}
static std::string ReadStep (const GS::ObjectState& os, Arm& arm, Int32 timeoutMs)
{
	if (!os.Get ("title", arm.title) || arm.title.IsEmpty ()) return "every step needs a title";
	GS::UniString press ("accept");
	os.Get ("press", press);
	arm.press = U8 (press);
	GS::Array<GS::ObjectState> fields;
	if (os.Get ("fields", fields)) {
		for (const GS::ObjectState& fo : fields) {
			Field f;
			Int32 panel = 0, item = 0;
			fo.Get ("panel", panel);
			if (!fo.Get ("item", item) || item <= 0) return "every field needs an item";
			f.panel = (short) panel;
			f.item  = (short) item;
			if (fo.Contains ("text"))      { f.kind = FieldKind::Text; fo.Get ("text", f.text); }
			else if (fo.Contains ("long")) { f.kind = FieldKind::Long; fo.Get ("long", f.longVal); }
			else if (fo.Contains ("real")) { f.kind = FieldKind::Real; fo.Get ("real", f.realVal); }
			else return "every field needs one of text, long or real";
			arm.fields.push_back (f);
		}
	}
	if (!WildcardOk (arm)) return "title \"*\" (any dialog) is allowed only with press \"cancel\" and no fields";
	arm.expires = NowMs () + (unsigned long long) (timeoutMs > 0 ? timeoutMs : 15000);
	return std::string ();
}

static std::string ArmFromParameters (const GS::ObjectState& parameters, std::vector<Arm>& arms)
{
	Int32 timeoutMs = 15000;
	parameters.Get ("timeoutMs", timeoutMs);
	GS::Array<GS::ObjectState> steps;
	if (parameters.Get ("steps", steps)) {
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
	return std::string ();
}

static void SetArms (const std::vector<Arm>& arms)
{
	gArms.clear ();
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
	                 "real":  { "type": "number",  "description": "Value of a length, angle or other number edit, in internal units." } },
	                 "required": ["item"] } },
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
		Int32 commandId = 0, developerId = 0, productId = 0;
		if (!parameters.Get ("commandId", commandId) || commandId <= 0) return Failed ("commandId is required");
		parameters.Get ("developerId", developerId);
		parameters.Get ("productId", productId);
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

GSErrCode RegisterInterface (void) { return NoError; }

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
	Log ("observer attached, JSON commands installed (namespace DialogSurfer)");
	return NoError;
}

GSErrCode FreeData (void)
{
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
