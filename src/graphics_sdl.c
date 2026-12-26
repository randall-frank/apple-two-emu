/*
 * graphics_sdl.c -- SDL2 replacement for the IrisGL graphics layer (graphics.c)
 *
 * Implements the USE_GL graphics interface declared in apple.h:
 *   Globals:  tpage, hgr1, hgr2, hgr_tab, pri_charset, alt_charset
 *   Routines: init_graphics, do_event, makenoise, grBUTTON, grC070,
 *             grTEXT, grHGR
 *
 * Screen buffers (tpage, hgr1, hgr2) preserve the original IrisGL bottom-up
 * row ordering (row 0 at the bottom, row 191 at the top) so the exported
 * layout stays identical to graphics.c. Rows are flipped vertically when
 * uploaded to the top-down SDL2 streaming texture in render_screen().
 */

#include "apple.h"
#include <SDL2/SDL.h>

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
static const Uint32 palette[16] = {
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

/* SDL2 state */
static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;
static SDL_Texture *texture = NULL;
static SDL_AudioDeviceID audio_dev = 0;
static Sint16 beep_buf[BEEP_SAMPLES];
static Uint32 framebuffer[SCREEN];
static Uint32 last_refresh = 0;
static int gr_initialized = 0;

static void shutdown_graphics(void)
{
    if (!gr_initialized)
        return;

    gr_initialized = 0;

    if (audio_dev != 0)
    {
        SDL_CloseAudioDevice(audio_dev);
        audio_dev = 0;
    }
    if (texture != NULL)
    {
        SDL_DestroyTexture(texture);
        texture = NULL;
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
    SDL_AudioSpec want;
    int i, half_period;

    half_period = BEEP_SAMPLE_RATE / (BEEP_FREQ_HZ * 2);
    if (half_period < 1)
        half_period = 1;

    for (i = 0; i < BEEP_SAMPLES; i++)
    {
        beep_buf[i] = ((i / half_period) & 1) ? 4096 : -4096;
    }

    SDL_zero(want);
    want.freq = BEEP_SAMPLE_RATE;
    want.format = AUDIO_S16SYS;
    want.channels = 1;
    want.samples = 512;

    audio_dev = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);
    if (audio_dev != 0)
    {
        SDL_PauseAudioDevice(audio_dev, 0);
    }
}

void makenoise(void)
{
    if (audio_dev != 0)
    {
        if (SDL_GetQueuedAudioSize(audio_dev) < (Uint32)(sizeof(beep_buf) * 2))
        {
            SDL_QueueAudio(audio_dev, beep_buf, sizeof(beep_buf));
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
    int dst_y, src_y, x;
    const short *hgr_buf;
    const short *src_row;
    Uint32 *dst_row;

    if (renderer == NULL || texture == NULL)
        return;

    if ((TEXT != 0) || (HIRES == 0))
    {
        /* TEXT and LORES */
        for (dst_y = 0; dst_y < SCREEN_H; dst_y++)
        {
            src_y = (SCREEN_H - 1) - dst_y;
            src_row = &tpage[src_y * SCREEN_W];
            dst_row = &framebuffer[dst_y * SCREEN_W];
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
            dst_row = &framebuffer[dst_y * SCREEN_W];
            for (x = 0; x < SCREEN_W; x++)
            {
                dst_row[x] = palette[src_row[x] & 0x0F];
            }
        }
        for (dst_y = 160; dst_y < SCREEN_H; dst_y++)
        {
            src_y = (SCREEN_H - 1) - dst_y;
            src_row = &tpage[src_y * SCREEN_W];
            dst_row = &framebuffer[dst_y * SCREEN_W];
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
            dst_row = &framebuffer[dst_y * SCREEN_W];
            for (x = 0; x < SCREEN_W; x++)
            {
                dst_row[x] = palette[src_row[x] & 0x0F];
            }
        }
    }

    SDL_UpdateTexture(texture, NULL, framebuffer, SCREEN_W * (int)sizeof(Uint32));
    SDL_RenderClear(renderer);
    SDL_RenderCopy(renderer, texture, NULL, NULL);
    SDL_RenderPresent(renderer);
}

void init_graphics(void)
{
    char title[128];
    int x, y, y1, yr, y2, ys, addr;

    /* Initialize SDL2 (audio is optional) */
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0)
    {
        if (SDL_Init(SDL_INIT_VIDEO) != 0)
        {
            fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
            exit(1);
        }
    }

    sprintf(title, "Simple Apple //e Emulator %s", A2E_VERSION);
    window = SDL_CreateWindow(title,
                              SDL_WINDOWPOS_UNDEFINED,
                              SDL_WINDOWPOS_UNDEFINED,
                              WIN_W, WIN_H,
                              SDL_WINDOW_RESIZABLE);
    if (window == NULL)
    {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        exit(1);
    }

    renderer = SDL_CreateRenderer(window, -1,
                                  SDL_RENDERER_ACCELERATED |
                                      SDL_RENDERER_PRESENTVSYNC);
    if (renderer == NULL)
    {
        renderer = SDL_CreateRenderer(window, -1, 0);
    }
    if (renderer == NULL)
    {
        fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        window = NULL;
        SDL_Quit();
        exit(1);
    }

    /* Preserve the 560x384 (2x vertical scale) aspect ratio when resized */
    SDL_RenderSetLogicalSize(renderer, WIN_W, WIN_H);

    texture = SDL_CreateTexture(renderer,
                                SDL_PIXELFORMAT_ARGB8888,
                                SDL_TEXTUREACCESS_STREAMING,
                                SCREEN_W, SCREEN_H);
    if (texture == NULL)
    {
        fprintf(stderr, "SDL_CreateTexture failed: %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        renderer = NULL;
        window = NULL;
        SDL_Quit();
        exit(1);
    }

    if (SDL_WasInit(SDL_INIT_AUDIO) != 0)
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

    SDL_StartTextInput();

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
    SDL_Keycode sym = key->keysym.sym;
    Uint16 mod = key->keysym.mod;

    /* Ctrl combinations produce ASCII control codes (0x00..0x1F) */
    if ((mod & KMOD_CTRL) != 0)
    {
        if (sym >= SDLK_a && sym <= SDLK_z)
        {
            MegaLastKey = (BYTE)((sym - SDLK_a + 1) | 0x80);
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
        if (key->repeat == 0)
        {
            if (mod & KMOD_ALT)
            {
                /* dirty the power-up byte csum */
                MegaPutMem((ADDR)0x3f4, (BYTE)0);
            }
            CPUReset();
        }
        break;
    case SDLK_F2: /* F2: Toggle color/bw */
        if (key->repeat == 0)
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
        if (key->repeat == 0)
        {
            MegaQuitDetect = 1;
        }
        break;
    case SDLK_F4: /* F4: shutdown */
        if (key->repeat == 0)
        {
            shutdown_graphics();
            exit(0);
        }
        break;
    case SDLK_F6: /* F6: boot slot 6 */
        if (key->repeat == 0)
        {
            dosver = 1;
            CPUReset();
            bootdos33();
            RamRead = 0;
        }
        break;
    case SDLK_F7: /* F7: boot slot 7 */
        if (key->repeat == 0)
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
    Uint32 now;

    if (!gr_initialized)
        return;

    while (SDL_PollEvent(&ev))
    {
        switch (ev.type)
        {
        case SDL_QUIT:
            shutdown_graphics();
            exit(0);
            break;

        case SDL_WINDOWEVENT:
            if (ev.window.event == SDL_WINDOWEVENT_EXPOSED ||
                ev.window.event == SDL_WINDOWEVENT_RESIZED ||
                ev.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)
            {
                needs_redraw = 1;
            }
            break;

        case SDL_TEXTINPUT:
            if ((SDL_GetModState() & KMOD_CTRL) == 0)
            {
                unsigned char ch = (unsigned char)ev.text.text[0];
                if (ch >= 0x20 && ch < 0x7f)
                {
                    MegaLastKey = (BYTE)(ch | 0x80);
                }
            }
            break;

        case SDL_KEYDOWN:
            handle_keydown(&ev.key);
            break;

        case SDL_MOUSEBUTTONDOWN:
            if (ev.button.button == SDL_BUTTON_MIDDLE)
            {
                int w, h;
                SDL_GetWindowSize(window, &w, &h);
                SDL_WarpMouseInWindow(window, w / 2, h / 2);
            }
            break;

        default:
            break;
        }
    }

    now = SDL_GetTicks();
    if (needs_redraw || (Uint32)(now - last_refresh) >= REFRESH_INTERVAL_MS)
    {
        render_screen();
        last_refresh = now;
    }
}

int grBUTTON(ADDR addr)
{
    Uint32 mbuttons;
    const Uint8 *keys;

    if (!gr_initialized)
        return 0;

    mbuttons = SDL_GetMouseState(NULL, NULL);
    keys = SDL_GetKeyboardState(NULL);

    switch (addr & 0xff)
    {
    case 0x61:
        return (((mbuttons & SDL_BUTTON(SDL_BUTTON_LEFT)) != 0) ||
                (keys[SDL_SCANCODE_LALT] != 0));
    case 0x62:
        return (((mbuttons & SDL_BUTTON(SDL_BUTTON_RIGHT)) != 0) ||
                (keys[SDL_SCANCODE_RALT] != 0));
    }
    return 0;
}

void grC070(void)
{
    int x, y, w, h;

    if (!gr_initialized || window == NULL)
        return;

    SDL_GetWindowSize(window, &w, &h);
    if (w <= 0)
        w = WIN_W;
    if (h <= 0)
        h = WIN_H;

    SDL_GetMouseState(&x, &y);
    if (x < 0)
        x = 0;
    if (x > w)
        x = w;
    if (y < 0)
        y = 0;
    if (y > h)
        y = h;

    paddle0 = (float)x / (float)w;
    paddle1 = (float)y / (float)h;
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