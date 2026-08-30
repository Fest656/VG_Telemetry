#include <stdio.h>
#include <windows.h>
#include "telemetry.h"

// https://learn.microsoft.com/en-us/previous-versions/ms810467(v=msdn.10)?redirectedfrom=MSDN

// The protocol transports data in the following format: [ Health; Armor; Mag; Reserve; Kills; Deaths ]

void telPrintState(GameState *statePtr, int tickCounter, int failCounter) {
    // On the first tick the terminal cursor does not need to be reset back to the top
    if (tickCounter > 1) {
        printf("\033[?25l\r\033[4A");
        // Hide cursor, bring it back and to the top
    }
    printf("Health: %3d \t Armor: %3d\n", statePtr->health,statePtr->armor);
    printf("Ammo: %2d \t Reserve: %3d\n", statePtr->magAmmo,statePtr->reserveAmmo);
    printf("Kills: %3d \t Deaths: %3d\n", statePtr->killCount,statePtr->deathCount);
    printf("Ticks: %d \t Fails: %1d\n", tickCounter, failCounter);
}

/*
https://learn.microsoft.com/en-us/windows/win32/devio/configuring-a-communications-resource
https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-createfilea
*/
int telOpenPort(const char *portName, HANDLE *handlePtr) {
    HANDLE comHandle = CreateFile(portName, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    if (comHandle == INVALID_HANDLE_VALUE) {
        DWORD error = GetLastError();
        printf("Error: telOpenPort could not open port '%s'. Win32 Error: %lu\n", portName, error);
        return 0;
    }
    *handlePtr = comHandle;
    return 1;
}

/*
https://learn.microsoft.com/en-us/windows/win32/api/winbase/ns-winbase-dcb
https://learn.microsoft.com/en-us/windows/win32/devio/configuring-a-communications-resource
https://learn.microsoft.com/en-us/previous-versions/windows/desktop/legacy/aa366877(v=vs.85) - SecureZeroMemory
https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-setcommstate
https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-getcommstate
*/
int telSetPort(HANDLE comHandle) {
    // Initialize the timeout struct zeroed out in all its memory
    COMMTIMEOUTS comTimeOut;
    SecureZeroMemory(&comTimeOut, sizeof(COMMTIMEOUTS));
    comTimeOut.ReadIntervalTimeout = READ_INTERVAL_TIMEOUT_MS;
    comTimeOut.ReadTotalTimeoutConstant = READ_TOTAL_TIMEOUT_CONSTANT_MS;
    comTimeOut.ReadTotalTimeoutMultiplier = READ_TOTAL_TIMEOUT_MULT_MS;
    comTimeOut.WriteTotalTimeoutConstant = WRITE_TOTAL_TIMEOUT_CONSTANT_MS;
    comTimeOut.WriteTotalTimeoutMultiplier = WRITE_TOTAL_TIMEOUT_MULT_MS;
    // Initialize the DCB struct zeroed out in all its memory
    DCB dcb;
    size_t dcbLen = sizeof(DCB);
    SecureZeroMemory(&dcb, dcbLen);

    if (!GetCommState(comHandle, &dcb)) {
        DWORD error = GetLastError();
        printf("Error: telSetPort could not get current COM configuration. Win32 Error: %lu\n", error);
        return 0;
    }

    // Configure the DCB struct
    dcb.DCBlength    = (DWORD)dcbLen;
    dcb.BaudRate     = BAUD_RATE;     
    dcb.ByteSize     = DATA_BITS;             
    dcb.Parity       = NOPARITY;      
    dcb.StopBits     = ONESTOPBIT;    
    dcb.fOutxCtsFlow = FALSE;
    dcb.fRtsControl  = RTS_CONTROL_ENABLE;
    dcb.fDtrControl  = DTR_CONTROL_ENABLE;
    dcb.fOutX        = FALSE; 
    dcb.fInX         = FALSE;

    
    if (!SetCommState(comHandle, &dcb)) {
        DWORD error = GetLastError();
        printf("Error: telSetPort could not apply COM configuration. Win32 Error: %lu\n", error);
        return 0;
    }

    if (!SetCommTimeouts(comHandle, &comTimeOut)) {
        DWORD error = GetLastError();
        printf("Error: telSetPort could not apply COM timeout configuration. Win32 Error: %lu\n", error);
        return 0;
    }

    return 1;
}

/*
https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-readfile
*/
int telReadPort(HANDLE comHandle) {
    char buffer[TEL_BUFFER];
    DWORD bytesToRead = TEL_BUFFER - 1; // Must reserve a byte for null terminator
    DWORD bytesRead;
    if (!ReadFile(comHandle, buffer, bytesToRead, &bytesRead, NULL)) {
        DWORD error = GetLastError();
        printf("Error: telReadPort failed to read from the COM port. Bytes read: %lu. Win32 Error: %lu\n", bytesRead, error);
        return 0;
    }
    buffer[bytesRead] = '\0';
    printf("%s", buffer);
    return 1;
}

// Through testing we verified only the health value could sometimes reach undesired numbers such as negatives, if characeter is dead ammo should also be zero
void telDataCheck(GameState *statePtr) {
    if (statePtr->health < 0) {
        statePtr->health = 0;
        statePtr->magAmmo = 0;
        statePtr->reserveAmmo = 0;
    }
}

/*
https://learn.microsoft.com/pt-br/cpp/c-runtime-library/reference/snprintf-snprintf-snprintf-l-snwprintf-snwprintf-l?view=msvc-170
https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-writefile
*/
int telSendState(GameState *statePtr, HANDLE comHandle) {
    char buffer[TEL_BUFFER];
    
    int bytesToWrite = snprintf(buffer, sizeof(buffer), "%d;%d;%d;%d;%d;%d\n", statePtr->health, statePtr->armor, statePtr->magAmmo, statePtr->reserveAmmo, statePtr->killCount, statePtr->deathCount);

    if (bytesToWrite < 0) {
        printf("Error: telSendState snprintf encoding failed.\n");
        return 0;
    }

    DWORD bytesWritten;
    
    if (!WriteFile(comHandle, buffer, bytesToWrite, &bytesWritten, NULL)) {
        DWORD error = GetLastError();
        printf("Error: telSendState failed to write to COM port. Bytes written: %lu. Win32 Error: %lu\n", bytesWritten, error);
        return 0;
    }
    
    return 1; 
}

