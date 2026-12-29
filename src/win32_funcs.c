#include <windows.h>

/* Windows functions used for console key checks when in curses mode */
int CheckForKeyPress(KEY_EVENT_RECORD *outKeyEvent)
{
    HANDLE hStdin = GetStdHandle(STD_INPUT_HANDLE);
    if (hStdin == INVALID_HANDLE_VALUE)
    {
        return 0;
    }
    DWORD numEvents = 0;
    if (!GetNumberOfConsoleInputEvents(hStdin, &numEvents) || numEvents == 0)
    {
        return 0;
    }
    INPUT_RECORD record;
    DWORD eventsRead = 0;
    // Loop while there are unread events in the buffer
    while (PeekConsoleInput(hStdin, &record, 1, &eventsRead) && eventsRead > 0)
    {
        // Consume the event from the buffer so it doesn't block future checks
        ReadConsoleInput(hStdin, &record, 1, &eventsRead);
        // Check if it is a key-down event
        if (record.EventType == KEY_EVENT && record.Event.KeyEvent.bKeyDown)
        {
            if (outKeyEvent != NULL)
            {
                *outKeyEvent = record.Event.KeyEvent;
                return 1;
            }
        }
        // Non-key events (mouse, focus, key-up) are discarded by the loop
    }

    return 1;
}

int WinGetPendingKey(char *data)
{
    KEY_EVENT_RECORD key;
    if (CheckForKeyPress(&key))
    {
        *data = key.uChar.AsciiChar;
        if (*data == 0)
            return 0;
        return 1;
    }
    return 0;
}
