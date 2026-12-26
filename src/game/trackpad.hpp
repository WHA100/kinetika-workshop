#pragma once
struct PadInput {
 float dx=0,dy=0,zoom=0,rotation=0;
 bool began=false,momentum=false,shift=false,smart=false;
};
void installPad();
void enablePad(bool active);
PadInput readPad();
void uninstallPad();
