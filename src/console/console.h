#ifndef CONSOLE_H
#define CONSOLE_H

#include <windows.h>

/*
Process console customization
All functions return 1 on success, 0 on failure.
Output parameters are only written on the success path.
*/

// Writes through handlePtr on success, the handle has GENERIC_READ and GENERIC_WRITE access rights
/*
This handle should not be closed as specified in the docs: The returned value is simply a copy of the value stored in the process table. The process itself is generally considered the owner of these handles and their lifetime.
*/
int consoleGetHandle(HANDLE *handlePtr);

// Configures the console to handle our costumization
int consoleSetCustom(HANDLE handle);

#endif