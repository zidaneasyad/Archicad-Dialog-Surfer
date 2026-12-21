// Platform switches every Archicad add-on source needs before ACAPinc.h.
#ifndef DIALOGSURFER_APIENVIR_H
#define DIALOGSURFER_APIENVIR_H

#if defined (_MSC_VER) && !defined (WINDOWS)
#define WINDOWS
#endif

#if defined (WINDOWS)
#include "Win32Interface.hpp"
#elif defined (macintosh)
#include <CoreServices/CoreServices.h>
#endif

#ifndef ACExtension
#define ACExtension
#endif

#endif
