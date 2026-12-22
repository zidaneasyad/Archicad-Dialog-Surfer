// Settings hook: while a tool's settings dialog is open, Archicad hands add-ons the element that dialog is editing
// (TBUI::IAPIToolUIData). Registered as a settings OBSERVER, not a settings panel, so nothing is added to the dialogs.
#ifndef DIALOGSURFER_SETTINGSHOOK_HPP
#define DIALOGSURFER_SETTINGSHOOK_HPP

#include "UniString.hpp"
#include "Array.hpp"
#include "ObjectState.hpp"

#include <string>
#include <vector>

namespace SettingsHook {

struct Write {
	std::string name;           // e.g. "sequence", "height", "useObjMaterials", "layer"
	double      value = 0.0;    // booleans: 0 or 1
};

void RegisterAll ();                                   // from RegisterInterface
void InstallAll (void (*log) (const std::string&));    // from Initialize

bool         Active ();        // a settings dialog that gives its element is open now
unsigned int ChangeCount ();   // how often a settings dialog reported that its element changed

// Writes fields of the element the open settings dialog holds, reads each back. Returns "" or what went wrong.
std::string Apply (const std::vector<Write>& writes, GS::Array<GS::ObjectState>& readBack);

}

#endif
