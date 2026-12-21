// Dialog Surfer: sees Archicad's own modal dialogs from inside (DG library) and, only when armed, fills and closes them.
// Unarmed it is read-only: it logs every modal dialog to %TEMP%\DialogSurfer.log and touches nothing.
//
// Two ways to arm it:
//   1. JSON commands, namespace "DialogSurfer", through API.ExecuteAddOnCommand on Archicad's JSON port
//      (Python, Tapir scripts, the official MCP server, any MCP server): RunDialogCommand, Arm, GetLastResult, GetVersion.
//   2. The arm file %TEMP%\DialogSurfer.arm (UTF-8), one shot, deleted before use:
//        title=New 3D Document     exact dialog title; nothing happens for any other dialog
//        set 4=FDOC-T1             text of a top-level item
//        set 20452/18=...          text of item 18 on the panel (tab page) with id 20452, as the log shows it
//        long 20452/18=1           integer value (check box, pop-up, radio)
//        real 20450/7=3.0          number value (length, angle ... edits, in Archicad's internal units)
//        press=accept              accept | cancel | none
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

#include <cstdio>
#include <share.h>
#include <typeinfo>
#include <cstring>
#include <string>
#include <vector>
#include <deque>

static const char* kVersion   = "0.2.0";
static const char* kNamespace = "DialogSurfer";

// --- Log ----------------------------------------------------------------------------------------------------------------

static FILE* gLog = nullptr;

static void Log (const char* text)
{
	if (gLog == nullptr) return;
	SYSTEMTIME t;
	GetLocalTime (&t);
	fprintf (gLog, "%02d:%02d:%02d.%03d  %s\n", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds, text);
	fflush (gLog);
}

static void Log (const GS::UniString& text) { Log (text.ToCStr (CC_UTF8).Get ()); }

static bool ValueKind (const char* cls)
{
	return strstr (cls, "Check") || strstr (cls, "Radio") || strstr (cls, "PopUp") || strstr (cls, "IntEdit") || strstr (cls, "Slider");
}

// Logs every item of a panel; descends into tab pages (settings dialogs keep their fields there).
static void WalkPanel (const DG::Panel& panel, int depth)
{
	char buf[512];
	const short panelId = panel.GetId ();
	const short items   = panel.GetItemCount ();
	for (short i = 0; i < items; ++i) {
		DG::Item* item = panel.GetItem (i);
		if (item == nullptr) continue;
		const short itemId = item->GetId ();
		const char* cls = typeid (*item).name ();
		GS::UniString text = DGGetItemText (panelId, itemId);
		if (ValueKind (cls))
			snprintf (buf, sizeof (buf), "%*s item %3d  %-30s val=%ld text=", 4 + 2 * depth, "", itemId, cls, (long) DGGetItemValLong (panelId, itemId));
		else
			snprintf (buf, sizeof (buf), "%*s item %3d  %-30s text=", 4 + 2 * depth, "", itemId, cls);
		Log (GS::UniString (buf) + text);
		DG::TabControl* tab = dynamic_cast<DG::TabControl*> (item);
		if (tab != nullptr && depth < 6) {
			const short pages = tab->GetItemCount ();
			for (short t = 1; t <= pages; ++t) {
				DG::TabPage* page = tab->GetTabPage (t);
				if (page == nullptr) continue;
				snprintf (buf, sizeof (buf), "%*s tab %d/%d (panel id %d, selected %d)", 6 + 2 * depth, "", t, pages, page->GetId (), tab->GetSelectedItem ());
				Log (buf);
				WalkPanel (*page, depth + 1);
			}
		}
	}
}

// Finds the panel (the dialog itself or one of its tab pages, at any depth) with the given id.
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

// --- Arms: what to do with the next dialog(s) -------------------------------------------------------------------------

enum class FieldKind { Text, Long, Real };

struct Field {
	short         panel = 0;      // 0 = the dialog itself
	short         item  = 0;
	FieldKind     kind  = FieldKind::Text;
	GS::UniString text;
	Int32         longVal = 0;
	double        realVal = 0.0;
};

struct Arm {
	GS::UniString      title;
	std::vector<Field> fields;
	std::string        press = "none";   // accept | cancel | none
	ULONGLONG          expires = 0;      // GetTickCount64 deadline; 0 = never (arm file)
};

static std::deque<Arm> gArms;            // JSON-armed steps, applied in order, one per dialog

struct Result {
	GS::UniString state = "idle";        // idle | armed | applied | expired | refused
	GS::UniString title;
	GS::UniString press;
	GS::Array<GS::ObjectState> readBack;
	GS::UniString message;
};

static Result gLast;

static bool ParseAddress (const std::string& addr, Field& f)
{
	size_t slash = addr.find ('/');
	if (slash == std::string::npos) { f.panel = 0; f.item = (short) atoi (addr.c_str ()); }
	else { f.panel = (short) atoi (addr.substr (0, slash).c_str ()); f.item = (short) atoi (addr.substr (slash + 1).c_str ()); }
	return f.item > 0;
}

// Reads %TEMP%\DialogSurfer.arm if present. Returns false when there is none.
static bool ReadArmFile (Arm& arm, std::wstring& pathOut)
{
	wchar_t path[MAX_PATH];
	GetTempPathW (MAX_PATH, path);
	wcscat_s (path, MAX_PATH, L"DialogSurfer.arm");
	pathOut = path;
	FILE* f = _wfsopen (path, L"rb", _SH_DENYNO);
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

static void ApplyFields (DG::ModalDialog* d, const Arm& arm)
{
	gLast = Result ();
	gLast.title = arm.title;
	gLast.press = GS::UniString (arm.press.c_str ());
	for (const Field& f : arm.fields) {
		short panelId = d->GetId ();
		if (f.panel != 0) {
			const DG::Panel* p = FindPanel (*d, f.panel);
			if (p == nullptr) {
				char buf[128];
				snprintf (buf, sizeof (buf), "[arm] panel %d not found: item %d left untouched", f.panel, f.item);
				Log (buf);
				gLast.readBack.Push (GS::ObjectState ("panel", (Int32) f.panel, "item", (Int32) f.item, "error", GS::UniString ("panel not found")));
				continue;
			}
			panelId = p->GetId ();
		}
		GS::ObjectState rb ("panel", (Int32) f.panel, "item", (Int32) f.item);
		char buf[160];
		switch (f.kind) {
			case FieldKind::Text:
				DGSetItemText (panelId, f.item, f.text);
				rb.Add ("text", DGGetItemText (panelId, f.item));
				snprintf (buf, sizeof (buf), "[arm] set %d/%d -> read back: ", f.panel, f.item);
				Log (GS::UniString (buf) + DGGetItemText (panelId, f.item));
				break;
			case FieldKind::Long:
				DGSetItemValLong (panelId, f.item, f.longVal);
				rb.Add ("long", (Int32) DGGetItemValLong (panelId, f.item));
				snprintf (buf, sizeof (buf), "[arm] long %d/%d=%ld -> read back: %ld", f.panel, f.item, (long) f.longVal, (long) DGGetItemValLong (panelId, f.item));
				Log (buf);
				break;
			case FieldKind::Real:
				DGSetItemValDouble (panelId, f.item, f.realVal);
				rb.Add ("real", DGGetItemValDouble (panelId, f.item));
				snprintf (buf, sizeof (buf), "[arm] real %d/%d=%g -> read back: %g", f.panel, f.item, f.realVal, DGGetItemValDouble (panelId, f.item));
				Log (buf);
				break;
		}
		gLast.readBack.Push (rb);
	}
	gLast.state = "applied";
	if (arm.press == "accept")      { Log ("[arm] PostCloseRequest(Accept)"); d->PostCloseRequest (DG::ModalDialog::Accept); }
	else if (arm.press == "cancel") { Log ("[arm] PostCloseRequest(Cancel)"); d->PostCloseRequest (DG::ModalDialog::Cancel); }
	else                            { Log ("[arm] no press"); }
}

// Called for the top-most modal dialog 400 ms after a modal state begins or deepens.
static void ApplyArm (DG::ModalDialog* d)
{
	// JSON-armed steps first.
	while (!gArms.empty () && gArms.front ().expires != 0 && GetTickCount64 () > gArms.front ().expires) {
		Log (GS::UniString ("[arm] expired, dropped: ") + gArms.front ().title);
		gLast.state = "expired";
		gLast.title = gArms.front ().title;
		gArms.pop_front ();
	}
	if (!gArms.empty ()) {
		if (d->GetTitle () != gArms.front ().title) {
			Log (GS::UniString ("[arm] armed for another dialog: ") + gArms.front ().title + " (left untouched)");
			return;
		}
		Arm arm = gArms.front ();
		gArms.pop_front ();
		ApplyFields (d, arm);
		return;
	}
	// Then the arm file.
	Arm arm;
	std::wstring path;
	if (!ReadArmFile (arm, path)) return;                       // not armed: read-only
	if (arm.title.IsEmpty () || d->GetTitle () != arm.title) {
		Log (GS::UniString ("[arm] arm file is for another dialog: ") + arm.title + " (left untouched)");
		return;
	}
	_wremove (path.c_str ());                                   // one shot, before acting
	ApplyFields (d, arm);
}

static void DumpModalDialogs (const char* when)
{
	char buf[512];
	int count = 0;
	DG::ModalDialog* top = nullptr;
	for (DG::ModalDialog* d = DG::GetFirstModalDialog (); d != nullptr; d = d->GetNextModalDialog (), ++count) {
		const short dialId = d->GetId ();
		snprintf (buf, sizeof (buf), "[%s] dialog id=%d items=%d type=%d title=", when, dialId, d->GetItemCount (), DGGetDialogType (dialId));
		Log (GS::UniString (buf) + d->GetTitle ());
		WalkPanel (*d, 0);
		top = d;
	}
	if (count == 0) {
		snprintf (buf, sizeof (buf), "[%s] no modal dialog found by DG::GetFirstModalDialog", when);
		Log (buf);
	}
	if (top != nullptr) ApplyArm (top);
}

static UINT_PTR gTimer = 0;

static VOID CALLBACK DelayedDump (HWND, UINT, UINT_PTR id, DWORD)
{
	KillTimer (nullptr, id);
	gTimer = 0;
	DumpModalDialogs ("+400ms");
}

static void ScheduleDump ()
{
	if (gTimer == 0) gTimer = SetTimer (nullptr, 0, 400, DelayedDump);
}

class SurferObserver : public DG::ApplicationObserver {
protected:
	void ModalStateBegin () override     { Log ("ModalStateBegin");     ScheduleDump (); }
	void ModalStateIncreased () override { Log ("ModalStateIncreased"); ScheduleDump (); }
	void ModalStateDecreased () override { Log ("ModalStateDecreased"); }
	void ModalStateEnd () override       { Log ("ModalStateEnd"); }
};

static SurferObserver* gObserver = nullptr;

// --- JSON commands ----------------------------------------------------------------------------------------------------

static GS::ObjectState Failed (const char* message)
{
	return GS::ObjectState ("succeeded", false, "error", GS::UniString (message));
}

// One step: {"title": "...", "fields": [{"panel": 20452, "item": 18, "text"|"long"|"real": ...}], "press": "accept"}
static bool ReadStep (const GS::ObjectState& os, Arm& arm, Int32 timeoutMs)
{
	if (!os.Get ("title", arm.title) || arm.title.IsEmpty ()) return false;
	GS::UniString press ("accept");
	os.Get ("press", press);
	arm.press = press.ToCStr (CC_UTF8).Get ();
	GS::Array<GS::ObjectState> fields;
	if (os.Get ("fields", fields)) {
		for (const GS::ObjectState& fo : fields) {
			Field f;
			Int32 panel = 0, item = 0;
			fo.Get ("panel", panel);
			if (!fo.Get ("item", item) || item <= 0) return false;
			f.panel = (short) panel;
			f.item  = (short) item;
			if (fo.Contains ("text"))      { f.kind = FieldKind::Text; fo.Get ("text", f.text); }
			else if (fo.Contains ("long")) { f.kind = FieldKind::Long; fo.Get ("long", f.longVal); }
			else if (fo.Contains ("real")) { f.kind = FieldKind::Real; fo.Get ("real", f.realVal); }
			else return false;
			arm.fields.push_back (f);
		}
	}
	arm.expires = GetTickCount64 () + (ULONGLONG) (timeoutMs > 0 ? timeoutMs : 15000);
	return true;
}

static GS::UniString ArmFromParameters (const GS::ObjectState& parameters, std::vector<Arm>& arms)
{
	Int32 timeoutMs = 15000;
	parameters.Get ("timeoutMs", timeoutMs);
	GS::Array<GS::ObjectState> steps;
	if (parameters.Get ("steps", steps)) {
		for (const GS::ObjectState& s : steps) {
			Arm a;
			if (!ReadStep (s, a, timeoutMs)) return "every step needs a title, and every field an item and one of text, long or real";
			arms.push_back (a);
		}
	} else {
		Arm a;
		if (!ReadStep (parameters, a, timeoutMs)) return "title is required, and every field needs an item and one of text, long or real";
		arms.push_back (a);
	}
	return GS::UniString ();
}

static const char* kStepSchema = R"(
	"title":     { "type": "string", "description": "The exact title of the dialog. Any other dialog is left untouched." },
	"fields":    { "type": "array", "items": { "type": "object", "properties": {
	                 "panel": { "type": "integer", "description": "The panel (tab page) id the log shows; 0 or missing = the dialog itself." },
	                 "item":  { "type": "integer" },
	                 "text":  { "type": "string" },
	                 "long":  { "type": "integer", "description": "Value of a check box, pop-up, radio button or integer edit." },
	                 "real":  { "type": "number",  "description": "Value of a length, angle or other number edit, in internal units." } },
	                 "required": ["item"] } },
	"press":     { "type": "string", "enum": ["accept", "cancel", "none"], "description": "Default accept." },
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
		GS::UniString err = ArmFromParameters (parameters, arms);
		if (!err.IsEmpty ()) return Failed (err.ToCStr (CC_UTF8).Get ());
		if (DGIsInModalState ()) return Failed ("a dialog is already open");

		DG::Command command ((ULong) commandId, (ULong) developerId, (ULong) productId);
		DG::CommandDescriptor* const* descriptor = DG::CommandDescriptor::GetCommandTable ().GetPtr (command);
		if (descriptor == nullptr || *descriptor == nullptr) return Failed ("Archicad has no command with this id");
		if (!(*descriptor)->IsEnabled ()) return Failed ("the command is not enabled now (e.g. it needs a selection or another window)");

		gArms.clear ();
		for (const Arm& a : arms) gArms.push_back (a);
		gLast = Result ();
		gLast.state = "armed";
		gLast.title = arms.front ().title;

		DG::Application* app = DG::Application::GetInstance ();
		if (app == nullptr || !app->PostCommandMessage (command)) {
			gArms.clear ();
			gLast.state = "refused";
			return Failed ("Archicad did not take the command");
		}
		Log (GS::UniString ("[json] RunDialogCommand posted, armed for: ") + arms.front ().title);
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
		GS::UniString err = ArmFromParameters (parameters, arms);
		if (!err.IsEmpty ()) return Failed (err.ToCStr (CC_UTF8).Get ());
		gArms.clear ();
		for (const Arm& a : arms) gArms.push_back (a);
		gLast = Result ();
		gLast.state = "armed";
		gLast.title = arms.front ().title;
		Log (GS::UniString ("[json] Arm, armed for: ") + arms.front ().title);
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
		GS::ObjectState os ("state", gLast.state, "title", gLast.title, "press", gLast.press, "pendingSteps", (Int32) gArms.size ());
		auto add = os.AddList<GS::ObjectState> ("readBack");
		for (const GS::ObjectState& rb : gLast.readBack) add (rb);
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
		return GS::ObjectState ("version", GS::UniString (kVersion), "observerAttached", gObserver != nullptr);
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
	wchar_t path[MAX_PATH];
	GetTempPathW (MAX_PATH, path);
	wcscat_s (path, L"DialogSurfer.log");
	gLog = _wfsopen (path, L"ab", _SH_DENYNO);   // shared: readable while Archicad runs
	Log (GS::UniString ("---- Dialog Surfer ") + kVersion + " loaded");

	ACAPI_AddOnAddOnCommunication_InstallAddOnCommandHandler (GS::NewOwned<RunDialogCommand> ());
	ACAPI_AddOnAddOnCommunication_InstallAddOnCommandHandler (GS::NewOwned<ArmCommand> ());
	ACAPI_AddOnAddOnCommunication_InstallAddOnCommandHandler (GS::NewOwned<GetLastResultCommand> ());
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
	if (gLog != nullptr) fclose (gLog);
	gLog = nullptr;
	return NoError;
}
