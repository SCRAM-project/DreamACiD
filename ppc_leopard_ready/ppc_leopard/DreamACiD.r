#define UseExtendedThingResource 1
#include <AudioUnit/AudioUnit.r>
#define RES_ID        1000
#define COMP_TYPE     kAudioUnitType_MusicDevice
#define COMP_SUBTYPE  'Td3m'
#define COMP_MANUF    'Scrm'
#define VERSION       0x00040200
#define NAME          "sCRAM: Dream ACiD v4.2"
#define DESCRIPTION   "Dream ACiD v4.2 TD-3-MO Acid & DarkPsy Synthesizer (PPC)"
#define ENTRY_POINT   "DreamACiD_AUEntry"
#include "AUResources.r"
#undef RES_ID
#undef COMP_TYPE
#undef COMP_SUBTYPE
#undef COMP_MANUF
#undef NAME
#undef DESCRIPTION
#undef ENTRY_POINT
#define RES_ID        2000
#define COMP_TYPE     kAudioUnitCarbonViewComponentType
#define COMP_SUBTYPE  'Td3m'
#define COMP_MANUF    'Scrm'
#define VERSION       0x00040200
#define NAME          "sCRAM: Dream ACiD v4.2 View"
#define DESCRIPTION   "Dream ACiD v4.2 Quartz 2D Carbon View"
#define ENTRY_POINT   "DreamACiD_ViewEntry"
#include "AUResources.r"
