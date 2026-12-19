/* gomios-lock: fullscreen lock screen with Apple-style oversized clock */
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <X11/Xft/Xft.h>
#include <security/pam_appl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static Display *dpy;
static Window win;
static int sw, sh;
static Pixmap bgpix;
static XftFont *f_clock, *f_date, *f_user, *f_hint;
static XftColor c_white, c_dim, c_accent;
static Colormap cmap;
static Visual *vis;

static XftColor xft_color(const char *hex) {
    XRenderColor rc;
    unsigned long v = strtoul(hex + 1, NULL, 16);
    rc.red = (v >> 16 & 0xFF) * 257; rc.green = (v >> 8 & 0xFF) * 257; rc.blue = (v & 0xFF) * 257; rc.alpha = 0xFFFF;
    XftColor out;
    XftColorAllocValue(dpy, vis, cmap, &rc, &out);
    return out;
}

static void draw_centered(XftDraw *d, XftFont *f, XftColor *col, const char *s, int cy) {
    XGlyphInfo ext;
    XftTextExtentsUtf8(dpy, f, (const FcChar8 *)s, strlen(s), &ext);
    XftDrawStringUtf8(d, col, f, (sw - ext.width) / 2, cy, (const FcChar8 *)s, strlen(s));
}

static void grab_keyboard(void) {
    for (int i = 0; i < 1000; i++) {
        if (XGrabKeyboard(dpy, DefaultRootWindow(dpy), True, GrabModeAsync,
                          GrabModeAsync, CurrentTime) == GrabSuccess)
            return;
        usleep(50000);
    }
}

static int pam_conv_fn(int nmsg, const struct pam_message **msg,
                       struct pam_response **resp, void *appdata) {
    char *pw = (char *)appdata;
    *resp = calloc(nmsg, sizeof(struct pam_response));
    for (int i = 0; i < nmsg; i++) {
        if (msg[i]->msg_style == PAM_PROMPT_ECHO_OFF)
            resp[i]->resp = strdup(pw);
    }
    return PAM_SUCCESS;
}

static int try_unlock(const char *user, const char *pw) {
    pam_handle_t *pamh = NULL;
    struct pam_conv conv = { pam_conv_fn, (void *)pw };
    int rc = pam_start("gomios-lock", user, &conv, &pamh);
    if (rc != PAM_SUCCESS) return 0;
    rc = pam_authenticate(pamh, 0);
    pam_end(pamh, rc);
    return rc == PAM_SUCCESS;
}

int main(int argc, char **argv) {
    const char *user = (argc > 1) ? argv[1] : getenv("USER");
    if (!user) user = "user";
    dpy = XOpenDisplay(NULL);
    if (!dpy) return 1;
    int scr = DefaultScreen(dpy);
    sw = DisplayWidth(dpy, scr); sh = DisplayHeight(dpy, scr);
    vis = DefaultVisual(dpy, scr);
    cmap = DefaultColormap(dpy, scr);
    XSetWindowAttributes wa;
    wa.override_redirect = True;
    wa.background_pixel = BlackPixel(dpy, scr);
    wa.event_mask = ExposureMask | KeyPressMask | StructureNotifyMask;
    win = XCreateWindow(dpy, DefaultRootWindow(dpy), 0, 0, sw, sh, 0,
                        CopyFromParent, InputOutput, CopyFromParent,
                        CWOverrideRedirect | CWBackPixel | CWEventMask, &wa);
    XMapRaised(dpy, win);
    grab_keyboard();

    bgpix = XCreatePixmap(dpy, win, sw, sh, DefaultDepth(dpy, scr));
    XGCValues gv;
    GC gc = XCreateGC(dpy, bgpix, 0, &gv);
    const char *bgpath = getenv("GOMIOS_LOCK_BG");
    int bg_done = 0;
    if (bgpath) {
        size_t want = (size_t)sw * sh * 4;
        FILE *bf = fopen(bgpath, "rb");
        if (bf) {
            char *buf = malloc(want);
            if (buf && fread(buf, 1, want, bf) == want) {
                XImage *img = XCreateImage(dpy, vis, 24, ZPixmap, 0,
                                           buf, sw, sh, 32, sw * 4);
                if (img) {
                    XPutImage(dpy, bgpix, gc, img, 0, 0, 0, 0, sw, sh);
                    XDestroyImage(img);
                    bg_done = 1;
                }
            }
            if (bf) fclose(bf);
        }
    }
    if (!bg_done) {
    XColor top, bot;
    top.red = 257; top.green = 7196; top.blue = 10794;
    bot.red = 0; bot.green = 24158; bot.blue = 31611;
    for (int y = 0; y < sh; y++) {
        double t = (double)y / sh;
        XColor c;
        c.red = top.red + (bot.red - top.red) * t;
        c.green = top.green + (bot.green - top.green) * t;
        c.blue = top.blue + (bot.blue - top.blue) * t;
        c.flags = DoRed | DoGreen | DoBlue;
        XAllocColor(dpy, cmap, &c);
        XSetForeground(dpy, gc, c.pixel);
        XDrawLine(dpy, bgpix, gc, 0, y, sw, y);
    }
    }
    XFreeGC(dpy, gc);

    char fontname[128];
    int cs = sh / 7;
    snprintf(fontname, sizeof fontname, "Inter:size=%d", cs);
    f_clock = XftFontOpenName(dpy, scr, fontname);
    if (!f_clock) f_clock = XftFontOpen(dpy, scr, XFT_FAMILY, XftTypeString, "Inter",
                        XFT_SIZE, XftTypeDouble, (double)cs, NULL);
    f_date = XftFontOpenName(dpy, scr, "Inter:size=28");
    if (!f_date) f_date = XftFontOpen(dpy, scr, XFT_FAMILY, XftTypeString, "sans",
                        XFT_SIZE, XftTypeDouble, 28.0, NULL);
    f_user = XftFontOpenName(dpy, scr, "Inter:size=20");
    if (!f_user) f_user = XftFontOpen(dpy, scr, XFT_FAMILY, XftTypeString, "sans",
                        XFT_SIZE, XftTypeDouble, 20.0, NULL);
    f_hint = XftFontOpenName(dpy, scr, "Inter:size=15");
    if (!f_hint) f_hint = XftFontOpen(dpy, scr, XFT_FAMILY, XftTypeString, "sans",
                        XFT_SIZE, XftTypeDouble, 15.0, NULL);
    c_white = xft_color("#F2F5FF");
    c_dim = xft_color("#C9D2F2");
    c_accent = xft_color("#7FA8FF");

    XftDraw *draw = XftDrawCreate(dpy, win, vis, cmap);
    char pw[128] = "";
    int unlock_try = 0, unlocked = 0;
    int mode = 0;
    int force = 1;
    char lastmin[8] = "";

    while (!unlocked) {
        time_t now = time(NULL);
        struct tm tmnow;
        localtime_r(&now, &tmnow);
        char minonly[8];
        strftime(minonly, sizeof minonly, "%M", &tmnow);
        int need = force || strcmp(minonly, lastmin) != 0 || mode == 1 || unlock_try;
        force = 0;

        if (need) {
            XSetWindowBackgroundPixmap(dpy, win, bgpix);
            XClearWindow(dpy, win);
            XftDrawChange(draw, win);
            char date[64], hh[8], clock[16];
            strftime(date, sizeof date, "%A, %B %-d", &tmnow);
            strftime(hh, sizeof hh, "%-I", &tmnow);
            snprintf(clock, sizeof clock, "%s:%s", hh, minonly);
            draw_centered(draw, f_date, &c_dim, date, sh / 2 - cs * 1.15);
            draw_centered(draw, f_clock, &c_white, clock, sh / 2 + cs * 0.35);
            if (mode == 1) {
                draw_centered(draw, f_user, &c_white, user, sh / 2 + cs * 1.6);
                char masked[129];
                int n = strlen(pw); if (n > 64) n = 64;
                for (int i = 0; i < n; i++) masked[i] = '*';
                masked[n] = 0;
                if (n) draw_centered(draw, f_user, &c_accent, masked, sh / 2 + cs * 2.0);
                else draw_centered(draw, f_hint, &c_dim, "Enter password", sh / 2 + cs * 2.0);
                if (unlock_try) draw_centered(draw, f_hint, &c_accent,
                    "Wrong password, try again", sh / 2 + cs * 2.4);
            } else {
                draw_centered(draw, f_hint, &c_dim,
                    "Press any key to unlock", sh / 2 + cs * 1.8);
            }
            XFlush(dpy);
            strcpy(lastmin, minonly);
            unlock_try = 0;
        }

        XEvent ev;
        XNextEvent(dpy, &ev);
        if (ev.type == Expose) { force = 1; continue; }
        if (ev.type == KeyPress) {
            KeySym ks; char buf[16];
            int n = XLookupString(&ev.xkey, buf, sizeof buf, &ks, NULL);
            if (mode == 0) { mode = 1; pw[0] = 0; }
            else if (ks == XK_Return || ks == XK_KP_Enter) {
                unlock_try = !try_unlock(user, pw);
                if (!unlock_try) unlocked = 1;
                pw[0] = 0;
            } else if (ks == XK_Escape) {
                mode = 0; pw[0] = 0;
            } else if (ks == XK_BackSpace) {
                int n2 = strlen(pw); if (n2) pw[n2 - 1] = 0;
            } else if (n == 1 && buf[0] >= 32 && buf[0] < 127) {
                int n2 = strlen(pw);
                if (n2 < (int)sizeof pw - 1) { pw[n2] = buf[0]; pw[n2 + 1] = 0; }
            }
        }
    }

    XUngrabKeyboard(dpy, CurrentTime);
    XDestroyWindow(dpy, win);
    XCloseDisplay(dpy);
    return 0;
}
