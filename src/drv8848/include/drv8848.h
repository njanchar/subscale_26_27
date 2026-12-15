#ifndef DRV8848_H
#define DRV8848_H

void drv8848Init();

//void cmdMotors(int cmdA, bool fwdA, int cmdB, bool fwdB);

void M1fwd(int cmd);
void M1rev(int cmd);
void M1brake();
void M1off();

void M2fwd(int cmd);
void M2rev(int cmd);
void M2brake();
void M2off();

void brakeMotors();

void offMotors();

#endif
