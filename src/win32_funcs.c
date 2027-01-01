#include <windows.h>
#include <stdint.h>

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

void WinUSleep(uint64_t microseconds)
{
    LARGE_INTEGER freq, start, current;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&start);

    // Calculate target ticks
    uint64_t target_ticks = (microseconds * freq.QuadPart) / 1000000ULL;

    while (1)
    {
        QueryPerformanceCounter(&current);
        if ((uint64_t)(current.QuadPart - start.QuadPart) >= target_ticks)
        {
            break;
        }
        _mm_pause(); // Hint to the CPU that this is a spin-wait loop
    }
}

uint64_t WinUTicks(void)
{
    static LARGE_INTEGER frequency = {0};
    if (frequency.QuadPart == 0)
    {
        QueryPerformanceFrequency(&frequency);
    }

    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);

    return (counter.QuadPart * 1000000ULL) / frequency.QuadPart;
}
