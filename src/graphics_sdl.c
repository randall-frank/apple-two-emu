/*
 * graphics_sdl.c -- SDL3 replacement for the IrisGL graphics layer (graphics.c)
 *
 * Implements the USE_GL graphics interface declared in apple.h:
 *   Globals:  tpage, hgr1, hgr2, hgr_tab, pri_charset, alt_charset
 *   Routines: init_graphics, do_event, makenoise, grBUTTON, grC070,
 *             grTEXT, grHGR
 *
 * Screen buffers (tpage, hgr1, hgr2) preserve the original IrisGL bottom-up
 * row ordering (row 0 at the bottom, row 191 at the top) so the exported
 * layout stays identical to graphics.c. Rows are flipped vertically when
 * uploaded to the top-down SDL3 streaming texture in render_screen().
 */

#include "apple.h"
#include <SDL3/SDL.h>

#include "icon_image.h"

/* Display geometry */
#define SCREEN_W 560
#define SCREEN_W_RAW 280
#define SCREEN_H 192
#define WIN_W 560
#define WIN_H 384
#define SCREEN (SCREEN_W * SCREEN_H) /* 107520 */

/* Target redraw interval (~60 Hz) */
#define REFRESH_INTERVAL_MS 16

/* Simple speaker beep parameters */
#define BEEP_SAMPLE_RATE 22050
#define BEEP_FREQ_HZ 1000
#define BEEP_DURATION_MS 80
#define BEEP_SAMPLES ((BEEP_SAMPLE_RATE * BEEP_DURATION_MS) / 1000)

/* Exported graphics globals (matching apple.h) */
short tpage[SCREEN];
/*
    'pre-image' with one byte per pixel, the lowest order bit is 1 if the pixel is 1,
    the high order bit is the bye high order bit.  No pixel scaling applied here.
*/
BYTE hgr1_raw[SCREEN_W_RAW * SCREEN_H];
BYTE hgr2_raw[SCREEN_W_RAW * SCREEN_H];
/* 'Computed' colors (index into the palette[] array) for HGR1 and HGR2 */
short hgr1[SCREEN];
short hgr2[SCREEN];
/* the pri.font and alt.font file contents */
extern short pri_charset[256][56];
extern short alt_charset[256][56];
/* for a given address in hgr space, the offset into hgr1/hgr2 */
int hgr_tab[8192];
/* for a given address in hgr space, the offset into hgr1_raw/hgr2_raw */
int hgr_raw_tab[8192];

/* toggle HGR between color and B&W */
int color_hgr = 1;

/* Apple //e lo-res color index -> IrisGL colormap index mapping */
static const short Lres[16] = {
    0, 1, 4, 13, 2, 15, 14, 12, 11, 9, 8, 5, 10, 3, 6, 7};

/*
 * ARGB8888 palette indexed by IrisGL colormap index (0..15).
 * Matches both the Lres[] mapping to Apple //e lo-res colors and the
 * original IrisGL font indices (0=black, 7=white, 4=blue, 3=yellow).
 */
static const uint32_t palette[16] = {
    0xFF000000U, /*  0: Black       (Lres[0])  */
    0xFFE31E60U, /*  1: Magenta     (Lres[1])  */
    0xFF00A360U, /*  2: Dark Green  (Lres[4])  */
    0xFFFFFF00U, /*  3: Yellow      (Lres[13]) */
    0xFF0000CCU, /*  4: Dark Blue   (Lres[2])  */
    0xFFFFA0D0U, /*  5: Pink        (Lres[11]) */
    0xFF72FFD0U, /*  6: Aqua        (Lres[14]) */
    0xFFFFFFFFU, /*  7: White       (Lres[15]) */
    0xFFAAAAAAU, /*  8: Light Gray  (Lres[10]) */
    0xFFFF6A3CU, /*  9: Orange      (Lres[9])  */
    0xFF14F53CU, /* 10: Light Green (Lres[12]) */
    0xFF607203U, /* 11: Brown       (Lres[8])  */
    0xFFD0C3FFU, /* 12: Light Blue  (Lres[7])  */
    0xFFFF44FDU, /* 13: Purple      (Lres[3])  */
    0xFF14CFFDU, /* 14: Medium Blue (Lres[6])  */
    0xFF555555U  /* 15: Dark Gray   (Lres[5])  */
};

/* SDL3 state */
static SDL_Window *window = NULL;
static SDL_Cursor *the_cursor = NULL;
static SDL_Renderer *renderer = NULL;
static SDL_Texture *texture = NULL;
static SDL_AudioStream *audio_stream = NULL;
static Sint16 beep_buf[BEEP_SAMPLES];
static uint64_t last_refresh = 0;
static int gr_initialized = 0;

static void shutdown_graphics(void)
{
    if (!gr_initialized)
        return;

    gr_initialized = 0;

    if (audio_stream != NULL)
    {
        SDL_DestroyAudioStream(audio_stream);
        audio_stream = NULL;
    }
    if (texture != NULL)
    {
        SDL_DestroyTexture(texture);
        texture = NULL;
    }
    if (the_cursor != NULL)
    {
        SDL_DestroyCursor(the_cursor);
    }
    if (renderer != NULL)
    {
        SDL_DestroyRenderer(renderer);
        renderer = NULL;
    }
    if (window != NULL)
    {
        SDL_DestroyWindow(window);
        window = NULL;
    }

    SDL_Quit();
}

static void init_audio(void)
{
    SDL_AudioSpec spec;
    int i, half_period;

    half_period = BEEP_SAMPLE_RATE / (BEEP_FREQ_HZ * 2);
    if (half_period < 1)
        half_period = 1;

    for (i = 0; i < BEEP_SAMPLES; i++)
    {
        beep_buf[i] = ((i / half_period) & 1) ? 4096 : -4096;
    }

    spec.format = SDL_AUDIO_S16;
    spec.channels = 1;
    spec.freq = BEEP_SAMPLE_RATE;

    audio_stream = SDL_OpenAudioDeviceStream(
        SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
    if (audio_stream != NULL)
    {
        SDL_ResumeAudioStreamDevice(audio_stream);
    }
}

void makenoise(void)
{
    if (audio_stream != NULL)
    {
        if (SDL_GetAudioStreamQueued(audio_stream) < (int)(sizeof(beep_buf) * 2))
        {
            SDL_PutAudioStreamData(audio_stream, beep_buf, (int)sizeof(beep_buf));
        }
    }
    else
    {
        putchar('\a');
        fflush(stdout);
    }
}

static void render_screen(void)
{
    int dst_y, src_y, x, pitch;
    BYTE *pixels;
    const short *hgr_buf;
    const short *src_row;
    uint32_t *dst_row;

    if (renderer == NULL || texture == NULL)
        return;

    if (!SDL_LockTexture(texture, NULL, (void **)&pixels, &pitch))
        return;

    if ((TEXT != 0) || (HIRES == 0))
    {
        /* TEXT and LORES */
        for (dst_y = 0; dst_y < SCREEN_H; dst_y++)
        {
            src_y = (SCREEN_H - 1) - dst_y;
            src_row = &tpage[src_y * SCREEN_W];
            dst_row = (uint32_t *)(pixels + (size_t)dst_y * (size_t)pitch);
            for (x = 0; x < SCREEN_W; x++)
            {
                dst_row[x] = palette[src_row[x] & 0x0F];
            }
        }
    }
    else if (MIXED)
    {
        /* Top 160 scanlines from active HGR page, bottom 32 from tpage */
        hgr_buf = PAGE2 ? hgr2 : hgr1;
        for (dst_y = 0; dst_y < 160; dst_y++)
        {
            src_y = (SCREEN_H - 1) - dst_y;
            src_row = &hgr_buf[src_y * SCREEN_W];
            dst_row = (uint32_t *)(pixels + (size_t)dst_y * (size_t)pitch);
            for (x = 0; x < SCREEN_W; x++)
            {
                dst_row[x] = palette[src_row[x] & 0x0F];
            }
        }
        for (dst_y = 160; dst_y < SCREEN_H; dst_y++)
        {
            src_y = (SCREEN_H - 1) - dst_y;
            src_row = &tpage[src_y * SCREEN_W];
            dst_row = (uint32_t *)(pixels + (size_t)dst_y * (size_t)pitch);
            for (x = 0; x < SCREEN_W; x++)
            {
                dst_row[x] = palette[src_row[x] & 0x0F];
            }
        }
    }
    else
    {
        /* Full-screen HGR */
        hgr_buf = PAGE2 ? hgr2 : hgr1;
        for (dst_y = 0; dst_y < SCREEN_H; dst_y++)
        {
            src_y = (SCREEN_H - 1) - dst_y;
            src_row = &hgr_buf[src_y * SCREEN_W];
            dst_row = (uint32_t *)(pixels + (size_t)dst_y * (size_t)pitch);
            for (x = 0; x < SCREEN_W; x++)
            {
                dst_row[x] = palette[src_row[x] & 0x0F];
            }
        }
    }

    SDL_UnlockTexture(texture);
    SDL_RenderClear(renderer);
    SDL_RenderTexture(renderer, texture, NULL, NULL);
    SDL_RenderPresent(renderer);
}

static SDL_Cursor *create_single_point_cursor(bool white_pixel)
{
    uint8_t data[1] = {white_pixel ? 0x00 : 0x80}; // 0 = white, 1 = black (where mask is 1)
    uint8_t mask[1] = {0x80};                      // 1 = visible, 0 = transparent

    // Create an 8x1 cursor with the hotspot at (0, 0)
    return SDL_CreateCursor(data, mask, 8, 1, 0, 0);
}

static SDL_Cursor *create_standard_arrow_cursor(void)
{
    // 16x16 standard arrow (2 bytes per row)
    static const uint8_t arrow_data[32] = {
        0x80, 0x00, // 10000000 00000000
        0xC0, 0x00, // 11000000 00000000
        0xA0, 0x00, // 10100000 00000000
        0x90, 0x00, // 10010000 00000000
        0x88, 0x00, // 10001000 00000000
        0x84, 0x00, // 10000100 00000000
        0x82, 0x00, // 10000010 00000000
        0x81, 0x00, // 10000001 00000000
        0x80, 0x80, // 10000000 10000000
        0x83, 0xC0, // 10000011 11000000
        0x92, 0x00, // 10010010 00000000
        0xA9, 0x00, // 10101001 00000000
        0xC9, 0x00, // 11001001 00000000
        0x84, 0x80, // 10000100 10000000
        0x04, 0x80, // 00000100 10000000
        0x03, 0x00  // 00000011 00000000
    };

    static const uint8_t arrow_mask[32] = {
        0x80, 0x00, // 10000000 00000000
        0xC0, 0x00, // 11000000 00000000
        0xE0, 0x00, // 11100000 00000000
        0xF0, 0x00, // 11110000 00000000
        0xF8, 0x00, // 11111000 00000000
        0xFC, 0x00, // 11111100 00000000
        0xFE, 0x00, // 11111110 00000000
        0xFF, 0x00, // 11111111 00000000
        0xFF, 0x80, // 11111111 10000000
        0xFF, 0xC0, // 11111111 11000000
        0xFE, 0x00, // 11111110 00000000
        0xEF, 0x00, // 11101111 00000000
        0xCF, 0x00, // 11001111 00000000
        0x87, 0x80, // 10000111 10000000
        0x07, 0x80, // 00000111 10000000
        0x03, 0x00  // 00000011 00000000
    };

    // Hotspot at (0, 0) for the tip of the arrow
    return SDL_CreateCursor(arrow_data, arrow_mask, 16, 16, 0, 0);
}

void set_icon_from_pixels(SDL_Window *window, const uint8_t *pixels, int width, int height)
{
    SDL_Surface *icon = SDL_CreateSurfaceFrom(
        width,
        height,
        SDL_PIXELFORMAT_RGBA32,
        (void*)pixels,
        width * 4);

    if (icon)
    {
        SDL_SetWindowIcon(window, icon);
        SDL_DestroySurface(icon);
    }
}

void init_graphics(void)
{
    char title[128];
    int x, y, y1, yr, y2, ys, addr;

    SDL_SetHint(SDL_HINT_MOUSE_DEFAULT_SYSTEM_CURSOR, "0");
    SDL_SetHint(SDL_HINT_MOUSE_DPI_SCALE_CURSORS, "0");

    /* Initialize SDL3 (audio is optional) */
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO))
    {
        if (!SDL_Init(SDL_INIT_VIDEO))
        {
            fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
            exit(1);
        }
    }

    sprintf(title, "Simple Apple //e Emulator %s", A2E_VERSION);
    window = SDL_CreateWindow(title, WIN_W, WIN_H, SDL_WINDOW_RESIZABLE);
    if (window == NULL)
    {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        exit(1);
    }

    the_cursor = create_single_point_cursor(true);
    if (the_cursor)
    {
        SDL_SetCursor(the_cursor);
    }

    set_icon_from_pixels(window, icon_pixel_data, ICON_PIXEL_DATA_WIDTH, ICON_PIXEL_DATA_HEIGHT);

    renderer = SDL_CreateRenderer(window, NULL);
    if (renderer == NULL)
    {
        fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
        if (the_cursor)
            SDL_DestroyCursor(the_cursor);
        SDL_DestroyWindow(window);
        window = NULL;
        SDL_Quit();
        exit(1);
    }

    SDL_SetRenderVSync(renderer, 0);

    /* Preserve the 560x384 (2x vertical scale) aspect ratio when resized */
    SDL_SetRenderLogicalPresentation(renderer, WIN_W, WIN_H,
                                     SDL_LOGICAL_PRESENTATION_LETTERBOX);

    texture = SDL_CreateTexture(renderer,
                                SDL_PIXELFORMAT_ARGB8888,
                                SDL_TEXTUREACCESS_STREAMING,
                                SCREEN_W, SCREEN_H);
    if (texture == NULL)
    {
        fprintf(stderr, "SDL_CreateTexture failed: %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        if (the_cursor)
            SDL_DestroyCursor(the_cursor);
        SDL_DestroyWindow(window);
        renderer = NULL;
        window = NULL;
        SDL_Quit();
        exit(1);
    }

    /* Keep pixels crisp (SDL3 defaults to linear scaling) */
    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);

    if ((SDL_WasInit(SDL_INIT_AUDIO) & SDL_INIT_AUDIO) != 0)
    {
        init_audio();
    }

    /* Set up the HGR lookup table (bottom-up layout matching graphics.c) */
    for (x = 0; x < 8192; x++)
    {
        hgr_tab[x] = -1;     /* prime holes */
        hgr_raw_tab[x] = -1; /* prime holes */
    }
    for (y = 0; y < SCREEN_H; y++)
    {
        y1 = y / 8;
        yr = y - (y1 * 8);
        y2 = y1 / 8;
        ys = y1 - (y2 * 8);
        addr = (y2 * 40) + (ys * 128) + (yr * 1024);
        for (x = 0; x < 40; x++)
        {
            hgr_tab[addr + x] = (((SCREEN_H - 1) - y) * SCREEN_W) + (x * 14);
            hgr_raw_tab[addr + x] = (((SCREEN_H - 1) - y) * SCREEN_W_RAW) + (x * 7);
        }
    }

    SDL_StartTextInput(window);

    gr_initialized = 1;
    atexit(shutdown_graphics);

    /* Initial screen draw */
    render_screen();
    last_refresh = SDL_GetTicks();

    WRAP_PRINTF("Function keys:\n\n");
    WRAP_PRINTF("F1: reset (alt=oa)\n");
    WRAP_PRINTF("F2: toggle HGR color/b&w\n");
    WRAP_PRINTF("F3: debugger\n");
    WRAP_PRINTF("F4: shutdown\n");
    WRAP_PRINTF("F6: boot slot 6\n");
    WRAP_PRINTF("F7: boot slot 7\n\n");
}

static void handle_keydown(const SDL_KeyboardEvent *key)
{
    SDL_Keycode sym = key->key;
    SDL_Keymod mod = key->mod;

    /* Ctrl combinations produce ASCII control codes (0x00..0x1F) */
    if ((mod & SDL_KMOD_CTRL) != 0)
    {
        if (sym >= SDLK_A && sym <= SDLK_Z)
        {
            MegaLastKey = (BYTE)((sym - SDLK_A + 1) | 0x80);
            return;
        }
        switch (sym)
        {
        case SDLK_2:
        case SDLK_AT:
            MegaLastKey = 0x00 | 0x80;
            return;
        case SDLK_LEFTBRACKET:
            MegaLastKey = 0x1b | 0x80;
            return;
        case SDLK_BACKSLASH:
            MegaLastKey = 0x1c | 0x80;
            return;
        case SDLK_RIGHTBRACKET:
            MegaLastKey = 0x1d | 0x80;
            return;
        case SDLK_6:
        case SDLK_CARET:
            MegaLastKey = 0x1e | 0x80;
            return;
        case SDLK_MINUS:
        case SDLK_UNDERSCORE:
            MegaLastKey = 0x1f | 0x80;
            return;
        default:
            break;
        }
    }

    switch (sym)
    {
    case SDLK_F1: /* F5: reset, alt-reset */
        if (!key->repeat)
        {
            if (mod & SDL_KMOD_ALT)
            {
                /* dirty the power-up byte csum */
                MegaPutMem((ADDR)0x3f4, (BYTE)0);
            }
            CPUReset();
        }
        break;
    case SDLK_F2: /* F2: Toggle color/bw */
        if (!key->repeat)
        {
            color_hgr = 1 - color_hgr;
            /* rebuild the hgr images */
            for (int addr = 0x2000; addr < 0x6000; addr++)
            {
                MegaPutMem(addr, MegaGetMem(addr));
            }
        }
        break;
    case SDLK_F3: /* F3: Debugger */
        if (!key->repeat)
        {
            MegaQuitDetect = 1;
        }
        break;
    case SDLK_F4: /* F4: shutdown */
        if (!key->repeat)
        {
            shutdown_graphics();
            exit(0);
        }
        break;
    case SDLK_F6: /* F6: boot slot 6 */
        if (!key->repeat)
        {
            dosver = 1;
            CPUReset();
            bootdos33();
            RamRead = 0;
        }
        break;
    case SDLK_F7: /* F7: boot slot 7 */
        if (!key->repeat)
        {
            dosver = 2;
            CPUReset();
            bootprodos();
            RamRead = 0;
        }
        break;
    case SDLK_RIGHT:
        MegaLastKey = 21 | 0x80;
        break;
    case SDLK_LEFT:
    case SDLK_BACKSPACE:
        MegaLastKey = 8 | 0x80;
        break;
    case SDLK_DOWN:
        MegaLastKey = 10 | 0x80;
        break;
    case SDLK_UP:
        MegaLastKey = 11 | 0x80;
        break;
    case SDLK_RETURN:
    case SDLK_KP_ENTER:
        MegaLastKey = 13 | 0x80;
        break;
    case SDLK_TAB:
        MegaLastKey = 9 | 0x80;
        break;
    case SDLK_ESCAPE:
        MegaLastKey = 27 | 0x80;
        break;
    case SDLK_DELETE:
        MegaLastKey = 0x7f | 0x80;
        break;
    default:
        break;
    }
}

void do_event(void)
{
    SDL_Event ev;
    int needs_redraw = 0;
    uint32_t now;

    if (!gr_initialized)
        return;

    while (SDL_PollEvent(&ev))
    {
        switch (ev.type)
        {
        case SDL_EVENT_QUIT:
            shutdown_graphics();
            exit(0);
            break;

        case SDL_EVENT_WINDOW_EXPOSED:
        case SDL_EVENT_WINDOW_RESIZED:
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
            needs_redraw = 1;
            break;

        case SDL_EVENT_TEXT_INPUT:
            if ((SDL_GetModState() & SDL_KMOD_CTRL) == 0)
            {
                unsigned char ch = (unsigned char)ev.text.text[0];
                if (ch >= 0x20 && ch < 0x7f)
                {
                    MegaLastKey = (BYTE)(ch | 0x80);
                }
            }
            break;

        case SDL_EVENT_KEY_DOWN:
            handle_keydown(&ev.key);
            break;

        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            if (ev.button.button == SDL_BUTTON_MIDDLE)
            {
                int w, h;
                SDL_GetWindowSize(window, &w, &h);
                SDL_WarpMouseInWindow(window, (float)w / 2.0f, (float)h / 2.0f);
            }
            break;

        default:
            break;
        }
    }

    now = SDL_GetTicks();
    if (needs_redraw || (now - last_refresh) >= REFRESH_INTERVAL_MS)
    {
        render_screen();
        last_refresh = now;
    }
}

int grBUTTON(ADDR addr)
{
    SDL_MouseButtonFlags mbuttons;
    const bool *keys;

    if (!gr_initialized)
        return 0;

    mbuttons = SDL_GetMouseState(NULL, NULL);
    keys = SDL_GetKeyboardState(NULL);

    switch (addr & 0xff)
    {
    case 0x61:
        return (((mbuttons & SDL_BUTTON_MASK(SDL_BUTTON_LEFT)) != 0) ||
                keys[SDL_SCANCODE_LALT]);
    case 0x62:
        return (((mbuttons & SDL_BUTTON_MASK(SDL_BUTTON_RIGHT)) != 0) ||
                keys[SDL_SCANCODE_RALT]);
    }
    return 0;
}

void grC070(void)
{
    float x, y;
    int w, h;

    if (!gr_initialized || window == NULL)
        return;

    SDL_GetWindowSize(window, &w, &h);
    if (w <= 0)
        w = WIN_W;
    if (h <= 0)
        h = WIN_H;

    SDL_GetMouseState(&x, &y);
    if (x < 0.0f)
        x = 0.0f;
    if (x > (float)w)
        x = (float)w;
    if (y < 0.0f)
        y = 0.0f;
    if (y > (float)h)
        y = (float)h;

    paddle0 = x / (float)w;
    paddle1 = y / (float)h;
}

// Handle a byte store into the text screen memory space
/* data = char, x,y = pos, col80 = 1 is 80 columns */
/* x = 0-79 (or 0-39 in 40-col), y = 0-23 */
void grTEXT(int data, int y, int x, int col80)
{
    int addr, x1, y1, i, bddr, d;

    if (y < 0 || y > 23)
        return;
    if (col80 != 0)
    {
        if (x < 0 || x > 79)
            return;
    }
    else
    {
        if (x < 0 || x > 39)
            return;
    }

    d = data & 0xff;

    addr = ((23 - y) * 8 + 7) * SCREEN_W;
    if (col80 != 0)
    {
        addr += (7 * x);
    }
    else
    {
        addr += (14 * x);
    }

    if (((!TEXT) && (!HIRES)) && ((y < 20) || (!MIXED)))
    {
        /* LORES */
        i = d & 0xf; /* top block */
        for (y1 = 0; y1 <= 3; y1++)
        {
            bddr = addr;
            for (x1 = 0; x1 <= 6; x1++)
            {
                if (col80 == 0)
                    tpage[bddr++] = Lres[i];
                tpage[bddr++] = Lres[i];
            }
            addr -= SCREEN_W;
        }
        i = d >> 4; /* bottom block */
        for (y1 = 0; y1 <= 3; y1++)
        {
            bddr = addr;
            for (x1 = 0; x1 <= 6; x1++)
            {
                if (col80 == 0)
                    tpage[bddr++] = Lres[i];
                tpage[bddr++] = Lres[i];
            }
            addr -= SCREEN_W;
        }
    }
    else
    {
        /* normal text */
        const short *glyph = ALTCHAR ? alt_charset[d] : pri_charset[d];
        i = 0;
        for (y1 = 0; y1 <= 7; y1++)
        {
            bddr = addr;
            for (x1 = 0; x1 <= 6; x1++)
            {
                if (col80 == 0)
                    tpage[bddr++] = glyph[i];
                tpage[bddr++] = glyph[i++];
            }
            addr -= SCREEN_W;
        }
    }
}

/* Color mapping notes:
Color  COLOR=  HCOLOR=)  4-Bit NTSC Pattern
Black    0      0           0000
Green   12      1           0011
Violet   3      2           1100
White   15      3           1111
Black    0      4           0000
Orange   9      5           1001
Cyan     6      6           0110
White   15      7           1111

From hgr color to lowres color:
*/
static const short Hres[8] = {
    0, 10, 13, 7, 0, 9, 14, 7};

static short get_artifact_color(int x, BYTE high_bit)
{
    bool is_odd = (x & 1) != 0;
    if ((high_bit & 0x80) == 0)
    {
        return is_odd ? Hres[1] : Hres[2];
    }
    else
    {
        return is_odd ? Hres[5] : Hres[6];
    }
}

static void update_hgr_scanline(int y, int x0, int x1, BYTE *raw, short *hgr)
{
    BYTE *p_raw = raw + (y * SCREEN_W_RAW);
    short *p_hgr = hgr + (y * SCREEN_W);
    for (int i = x0; i < x1; i++)
    {
        int color = 0;
        if ((i < 0) || (i > 279))
            continue;
        BYTE curr = p_raw[i];
        BYTE prev = (i > 0) ? p_raw[i - 1] : (curr & 0x80);
        BYTE next = (i < 279) ? p_raw[i + 1] : (curr & 0x80);
        if ((curr & 1) == 1)
        {
            if (((prev & 1) == 1) || ((next & 1) == 1))
            {
                color = Hres[3];
            }
            else
            {
                color = get_artifact_color(i, curr);
            }
        }
        else
        {
            // Handle 1-0-1 color fill between same-colored pixels
            if (((prev & 1) == 1) || ((next & 1) == 1))
            {
                color = get_artifact_color(i - 1, prev);
            }
            else
            {
                color = Hres[0];
            }
        }
        p_hgr[i * 2] = color;
        p_hgr[i * 2 + 1] = color;
    }
}

/* update the raw pixel buffers */
void grHGR(ADDR addr, BYTE data)
{
    if (!gr_initialized)
        return;

    if (color_hgr)
    {
        /* what is the offset into the color buffer for this address */
        int idx = hgr_raw_tab[addr & 0x1fff];
        /* pixel location */
        int row = idx / SCREEN_W_RAW;
        int col = idx % SCREEN_W_RAW;
        /* screen hole check */
        if (idx == -1)
            return;

        int tdata = data;
        BYTE *buf = (addr > 0x3fff) ? hgr2_raw : hgr1_raw;
        for (int i = 0; i <= 6; i++)
        {
            /* save the pixel and the high order bit */
            BYTE pixel = (tdata & 1) | (data & 0x80);
            buf[idx++] = pixel;
            tdata >>= 1;
        }
        /* update hgr1/hgr2 from raw buffers */
        short *out = (addr > 0x3fff) ? hgr2 : hgr1;
        update_hgr_scanline(row, col - 1, col + 8, buf, out);
    }
    else
    {
        // what is the offset into the color buffer for this address
        int idx = hgr_tab[addr & 0x1fff];
        // screen hole check
        if (idx == -1)
            return;

        int tdata = data;
        short *buf = (addr > 0x3fff) ? hgr2 : hgr1;
        for (int i = 0; i <= 6; i++)
        {
            short color = (tdata & 1) ? 7 : 0;
            buf[idx++] = color;
            buf[idx++] = color;
            tdata >>= 1;
        }
    }
}


