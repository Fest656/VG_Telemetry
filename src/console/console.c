#include "console.h"
#include <windows.h>
#include <stdio.h>

/*
https://learn.microsoft.com/en-us/windows/console/getstdhandle
https://learn.microsoft.com/en-us/windows/console/console-virtual-terminal-sequences
*/
int consoleGetHandle(HANDLE *handlePtr) {
    HANDLE handle = GetStdHandle(STD_OUTPUT_HANDLE);
    if (handle == INVALID_HANDLE_VALUE || handle == NULL) {
        DWORD error = GetLastError();
        printf("Error: consoleGetHandle could not get console standard output handle. Win32 Error: %lu\n", error);
        return 0;
    }
    *handlePtr = handle;
    return 1;
}

/*
https://learn.microsoft.com/en-us/windows/console/getconsolemode
https://learn.microsoft.com/en-us/windows/console/setconsolemode
*/
int consoleSetCustom(HANDLE handle) {
    DWORD consoleMode; 
    if (!GetConsoleMode(handle, &consoleMode)) {
        DWORD error = GetLastError();
        printf("Error: consoleSetCustom could not get console standard configuration. Win32 Error: %lu\n",error);
        return 0;
    }

    if (!SetConsoleMode(handle, (consoleMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING))) {
        DWORD error = GetLastError();
        printf("Error: consoleSetCustom could not set console standard configuration. Win32 Error: %lu\n",error);
        return 0;
    }
    return 1;
}