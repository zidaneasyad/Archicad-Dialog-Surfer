#include "APIEnvir.h"
#include "ACAPinc.h"

#include "IAPIToolUIData.hpp"
#include "SettingsHook.hpp"

#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <memory>

namespace SettingsHook {

// --- The fields it can write: a short list on purpose. Tapir's SetElementFields covers the rest without a dialog. ------

enum class Kind { Bool, Short, Int, Real };

struct FieldDef {
	API_ElemTypeID type;
	const char*    name;
	size_t         offset;
	Kind           kind;
};

template <typename T> struct KindOf;
template <> struct KindOf<bool>   { static const Kind value = Kind::Bool; };
template <> struct KindOf<short>  { static const Kind value = Kind::Short; };
template <> struct KindOf<Int32>  { static const Kind value = Kind::Int; };
template <> struct KindOf<double> { static const Kind value = Kind::Real; };

#define HOOK_FIELD(ID, TYPE, NAME) { ID, #NAME, offsetof (TYPE, NAME), KindOf<decltype (TYPE::NAME)>::value }

static const FieldDef kFields[] = {
	HOOK_FIELD (API_WallID,   API_WallType,   sequence),
	HOOK_FIELD (API_WallID,   API_WallType,   height),
	HOOK_FIELD (API_WallID,   API_WallType,   thickness),
	HOOK_FIELD (API_WallID,   API_WallType,   bottomOffset),
	HOOK_FIELD (API_WallID,   API_WallType,   topOffset),
	HOOK_FIELD (API_SlabID,   API_SlabType,   thickness),
	HOOK_FIELD (API_SlabID,   API_SlabType,   level),
	HOOK_FIELD (API_BeamID,   API_BeamType,   sequence),
	HOOK_FIELD (API_BeamID,   API_BeamType,   level),
	HOOK_FIELD (API_BeamID,   API_BeamType,   offset),
	HOOK_FIELD (API_ColumnID, API_ColumnType, height),
	HOOK_FIELD (API_ColumnID, API_ColumnType, bottomOffset),
	HOOK_FIELD (API_ColumnID, API_ColumnType, topOffset),
	HOOK_FIELD (API_ObjectID, API_ObjectType, useObjMaterials),
	HOOK_FIELD (API_ObjectID, API_ObjectType, useObjPens),
	HOOK_FIELD (API_ObjectID, API_ObjectType, useObjLtypes),
	HOOK_FIELD (API_ObjectID, API_ObjectType, level),
	HOOK_FIELD (API_ObjectID, API_ObjectType, xRatio),
	HOOK_FIELD (API_ObjectID, API_ObjectType, yRatio),
	HOOK_FIELD (API_LampID,   API_LampType,   useObjMaterials),
	HOOK_FIELD (API_LampID,   API_LampType,   level),
	HOOK_FIELD (API_MeshID,   API_MeshType,   level),
	HOOK_FIELD (API_ZoneID,   API_ZoneType,   roomHeight),
	HOOK_FIELD (API_ZoneID,   API_ZoneType,   roomBaseLev),
};

#undef HOOK_FIELD

static const API_ElemTypeID kTools[] = {
	API_WallID, API_ColumnID, API_BeamID, API_SlabID, API_RoofID, API_ShellID, API_MeshID, API_MorphID,
	API_ObjectID, API_LampID, API_WindowID, API_DoorID, API_SkylightID, API_ZoneID
};
static const size_t kToolCount = sizeof (kTools) / sizeof (kTools[0]);

// --- State --------------------------------------------------------------------------------------------------------------

static void (*gLog) (const std::string&) = nullptr;
static bool         gRegistered[kToolCount] = {};
static unsigned int gChanges = 0;

static void Say (const std::string& text) { if (gLog != nullptr) gLog ("[hook] " + text); }

class Session : public TBUI::IAPIToolUIDataObserver {
public:
	explicit Session (TBUI::IAPIToolUIData* d) : data (d) { data->AttachObserver (this); }
	~Session () { data->DetachObserver (this); }

	void APIElementChanged (const TBUI::APIElemDefaultFieldMask& mask) override
	{
		++gChanges;
		try {
			Say (std::string ("element changed:") + (mask.GetOriginalFieldsChanged () ? " fields" : "") +
			     (mask.GetRegDataChanged () ? " userdata" : "") + (mask.GetPropertiesChanged () ? " properties" : ""));
		} catch (...) {}
	}

	TBUI::IAPIToolUIData* data;
	int                   refs = 1;       // Archicad tells every registered tool about the same dialog
	std::chrono::steady_clock::time_point born = std::chrono::steady_clock::now ();
};

static std::vector<std::unique_ptr<Session>> gSessions;     // the last one belongs to the topmost settings dialog

static GSErrCode OnCreate (void* uiData)
{
	if (uiData == nullptr) return NoError;
	try {
		for (auto& s : gSessions)
			if (s->data == reinterpret_cast<TBUI::IAPIToolUIData*> (uiData)) { ++s->refs; return NoError; }
		gSessions.push_back (std::make_unique<Session> (reinterpret_cast<TBUI::IAPIToolUIData*> (uiData)));
		Say ("settings dialog element available");
	} catch (...) {
		Say ("could not attach to the settings dialog");
	}
	return NoError;
}

static GSErrCode OnDestroy (void* uiData)
{
	for (size_t i = gSessions.size (); i > 0; --i) {
		if (gSessions[i - 1]->data != reinterpret_cast<TBUI::IAPIToolUIData*> (uiData)) continue;
		if (--gSessions[i - 1]->refs <= 0) gSessions.erase (gSessions.begin () + (std::ptrdiff_t) (i - 1));
		return NoError;
	}
	// Archicad did not give back the pointer it created with: the newest dialog is the one closing.
	if (!gSessions.empty ()) gSessions.pop_back ();
	return NoError;
}

void RegisterAll ()
{
	for (size_t i = 0; i < kToolCount; ++i)
		gRegistered[i] = ACAPI_AddOnIntegration_RegisterSettingsObserver (API_ElemType (kTools[i])) == NoError;
}

void InstallAll (void (*log) (const std::string&))
{
	gLog = log;
	int ok = 0;
	for (size_t i = 0; i < kToolCount; ++i)
		if (gRegistered[i] && ACAPI_AddOnIntegration_InstallSettingsHandler (API_ElemType (kTools[i]), OnCreate, OnDestroy) == NoError) ++ok;
	Say ("settings observers installed for " + std::to_string (ok) + " of " + std::to_string (kToolCount) + " tools");
}

bool Active ()              { return !gSessions.empty (); }
unsigned int ChangeCount () { return gChanges; }

// --- Writing --------------------------------------------------------------------------------------------------------------

static double ReadField (const char* p, Kind kind)
{
	switch (kind) {
		case Kind::Bool:  { bool v;   memcpy (&v, p, sizeof (v)); return v ? 1.0 : 0.0; }
		case Kind::Short: { short v;  memcpy (&v, p, sizeof (v)); return v; }
		case Kind::Int:   { Int32 v;  memcpy (&v, p, sizeof (v)); return v; }
		case Kind::Real:  { double v; memcpy (&v, p, sizeof (v)); return v; }
	}
	return 0.0;
}

static void WriteField (char* p, Kind kind, double value)
{
	switch (kind) {
		case Kind::Bool:  { bool v   = value != 0.0;                  memcpy (p, &v, sizeof (v)); break; }
		case Kind::Short: { short v  = (short) std::lround (value);   memcpy (p, &v, sizeof (v)); break; }
		case Kind::Int:   { Int32 v  = (Int32) std::lround (value);   memcpy (p, &v, sizeof (v)); break; }
		case Kind::Real:  { double v = value;                         memcpy (p, &v, sizeof (v)); break; }
	}
}

static const FieldDef* FindField (API_ElemTypeID type, const std::string& name)
{
	for (const FieldDef& f : kFields) if (f.type == type && name == f.name) return &f;
	return nullptr;
}

std::string Apply (const std::vector<Write>& writes, GS::Array<GS::ObjectState>& readBack)
{
	if (writes.empty ()) return std::string ();
	if (gSessions.empty ()) return "no open settings dialog gives its element";
	// One dialog tells all 14 tools at once (seen live). Sessions made at different moments are different dialogs: never
	// write the one underneath.
	if (gSessions.back ()->born - gSessions.front ()->born > std::chrono::milliseconds (300)) return "more than one settings dialog is open";
	Say (std::to_string (gSessions.size ()) + " session(s) for this dialog");
	TBUI::IAPIToolUIData* data = gSessions.back ()->data;

	// API_Element is large: keep it off the stack. Zeroed, as GetAPIElement fills only what the element has.
	std::unique_ptr<API_Element> elem (new API_Element);
	std::unique_ptr<API_Element> mask (new API_Element);
	BNZeroMemory (elem.get (), sizeof (API_Element));
	ACAPI_ELEMENT_MASK_CLEAR (*mask);
	data->GetAPIElement (elem.get ());
	const API_ElemTypeID type = elem->header.type.typeID;

	char* e = reinterpret_cast<char*> (elem.get ());
	char* m = reinterpret_cast<char*> (mask.get ());
	for (const Write& w : writes) {                              // all or nothing: check every name first
		if (w.name != "layer" && FindField (type, w.name) == nullptr)
			return "the hook has no field \"" + w.name + "\" for this element type (use Tapir SetElementFields)";
	}
	for (const Write& w : writes) {
		if (w.name == "layer") {
			elem->header.layer = ACAPI_CreateAttributeIndex ((Int32) std::lround (w.value));
			ACAPI_ELEMENT_MASK_SET (*mask, API_Elem_Head, layer);
			continue;
		}
		const FieldDef* f = FindField (type, w.name);
		WriteField (e + f->offset, f->kind, w.value);
		m[f->offset] = -1;                                       // what ACAPI_ELEMENT_MASK_SET does
	}
	const GSErrCode err = data->SetAPIElement (elem.get (), mask.get ());
	if (err != NoError) return "the settings dialog refused the element change, error " + std::to_string (err);

	BNZeroMemory (elem.get (), sizeof (API_Element));
	data->GetAPIElement (elem.get ());
	std::string problem;
	for (const Write& w : writes) {
		const double got = w.name == "layer" ? (double) elem->header.layer.ToInt32_Deprecated ()
		                                     : ReadField (e + FindField (type, w.name)->offset, FindField (type, w.name)->kind);
		readBack.Push (GS::ObjectState ("elementField", GS::UniString (w.name.c_str (), CC_UTF8), "real", got));
		if (std::fabs (got - w.value) > 1e-6) problem = "the settings dialog did not keep \"" + w.name + "\"";
	}
	return problem;
}

}
