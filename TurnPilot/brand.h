#pragma once
#include "tp_logo_240.h"
constexpr int logoLeft=(320-tp_logo_240_w)/2, logoTop=60;
#define TP_BASE_VERSION "v0.6"
#ifndef TP_RC
#define TP_RC 0  // Set to 0 for a stable release.
#endif
#define TP_STR_INNER(x) #x
#define TP_STR(x) TP_STR_INNER(x)
constexpr char FW_VERSION[]=TP_BASE_VERSION;
#if TP_RC > 0
constexpr char DISPLAY_VERSION[]=TP_BASE_VERSION " RC" TP_STR(TP_RC);
#else
constexpr char DISPLAY_VERSION[]=TP_BASE_VERSION;
#endif
static_assert(sizeof(FW_VERSION)==5 && FW_VERSION[0]=='v' && FW_VERSION[2]=='.' &&
  FW_VERSION[1]>='0' && FW_VERSION[1]<='9' && FW_VERSION[3]>='0' && FW_VERSION[3]<='9',"Expected vX.Y");
// The RGB565 wordmark lives in flash. Preserve antialiasing and the orange visor.
template<class Put> inline void logoRow(int y,Put put){
  if(y<logoTop || y>=logoTop+tp_logo_240_h) return;
  const uint16_t* row=tp_logo_240+(y-logoTop)*tp_logo_240_w;
  for(int x=0;x<tp_logo_240_w;x++) if(row[x]) put(logoLeft+x,row[x]);
}
