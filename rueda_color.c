#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/keysym.h>
#include <X11/cursorfont.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define WIN_W 300
#define WIN_H 355
#define WHEEL_CX 130
#define WHEEL_CY 140
#define WHEEL_R  110
#define BAR_X    260
#define BAR_Y    30
#define BAR_W    20
#define BAR_H    220

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static unsigned long hsv_to_rgb(double h, double s, double v) {
    double c = v * s;
    double x = c * (1.0 - fabs(fmod(h / 60.0, 2.0) - 1.0));
    double m = v - c;
    double r = 0, g = 0, b = 0;

    if (h < 60)       { r = c; g = x; b = 0; }
    else if (h < 120) { r = x; g = c; b = 0; }
    else if (h < 180) { r = 0; g = c; b = x; }
    else if (h < 240) { r = 0; g = x; b = c; }
    else if (h < 300) { r = x; g = 0; b = c; }
    else              { r = c; g = 0; b = x; }

    unsigned long R = (unsigned long)((r + m) * 255.0 + 0.5);
    unsigned long G = (unsigned long)((g + m) * 255.0 + 0.5);
    unsigned long B = (unsigned long)((b + m) * 255.0 + 0.5);
    if (R > 255) R = 255;
    if (G > 255) G = 255;
    if (B > 255) B = 255;
    return (R << 16) | (G << 8) | B;
}

static void rgb_to_hsv(unsigned char r, unsigned char g, unsigned char b,
                       double *h, double *s, double *v) {
    double rf = r / 255.0, gf = g / 255.0, bf = b / 255.0;
    double max = rf > gf ? (rf > bf ? rf : bf) : (gf > bf ? gf : bf);
    double min = rf < gf ? (rf < bf ? rf : bf) : (gf < bf ? gf : bf);
    double d = max - min;

    *v = max;
    *s = (max == 0.0) ? 0.0 : (d / max);

    if (d == 0.0) {
        *h = 0.0;
    } else if (max == rf) {
        *h = 60.0 * fmod(((gf - bf) / d), 6.0);
    } else if (max == gf) {
        *h = 60.0 * (((bf - rf) / d) + 2.0);
    } else {
        *h = 60.0 * (((rf - gf) / d) + 4.0);
    }
    if (*h < 0.0) *h += 360.0;
}

static void dibujar_ui(unsigned int *buf, double cur_h, double cur_s, double cur_v) {
    unsigned long bg = 0x161b22;
    for (int i = 0; i < WIN_W * WIN_H; i++) buf[i] = bg;

    for (int y = WHEEL_CY - WHEEL_R; y <= WHEEL_CY + WHEEL_R; y++) {
        for (int x = WHEEL_CX - WHEEL_R; x <= WHEEL_CX + WHEEL_R; x++) {
            double dx = x - WHEEL_CX;
            double dy = y - WHEEL_CY;
            double dist = hypot(dx, dy);
            if (dist <= WHEEL_R) {
                double angle = atan2(dy, dx) * 180.0 / M_PI;
                if (angle < 0) angle += 360.0;
                double sat = dist / WHEEL_R;
                buf[y * WIN_W + x] = hsv_to_rgb(angle, sat, cur_v);
            }
        }
    }

    double rad = cur_h * M_PI / 180.0;
    int sel_x = WHEEL_CX + (int)(cos(rad) * cur_s * WHEEL_R);
    int sel_y = WHEEL_CY + (int)(sin(rad) * cur_s * WHEEL_R);
    unsigned long ring_col = (cur_v > 0.5) ? 0x000000 : 0xffffff;
    for (int dy = -4; dy <= 4; dy++) {
        for (int dx = -4; dx <= 4; dx++) {
            double d = hypot(dx, dy);
            if (d >= 2.5 && d <= 4.2) {
                int px = sel_x + dx, py = sel_y + dy;
                if (px >= 0 && px < WIN_W && py >= 0 && py < WIN_H)
                    buf[py * WIN_W + px] = ring_col;
            }
        }
    }

    for (int y = 0; y < BAR_H; y++) {
        double v = 1.0 - ((double)y / BAR_H);
        unsigned long col = hsv_to_rgb(cur_h, cur_s, v);
        for (int x = 0; x < BAR_W; x++) {
            buf[(BAR_Y + y) * WIN_W + (BAR_X + x)] = col;
        }
    }

    int vy = BAR_Y + (int)((1.0 - cur_v) * (BAR_H - 1));
    for (int x = BAR_X - 3; x < BAR_X + BAR_W + 3; x++) {
        if (x >= 0 && x < WIN_W && vy >= 0 && vy < WIN_H)
            buf[vy * WIN_W + x] = 0xffffff;
    }

    unsigned long elegido = hsv_to_rgb(cur_h, cur_s, cur_v);
    for (int y = 275; y < 325; y++) {
        for (int x = 20; x < 280; x++) {
            buf[y * WIN_W + x] = elegido;
        }
    }
}

static void leer_pixel_root(Display *dpy, Window root, int x_root, int y_root,
                            double *h, double *s, double *v) {
    int sw = DisplayWidth(dpy, DefaultScreen(dpy));
    int sh = DisplayHeight(dpy, DefaultScreen(dpy));
    if (x_root < 0) x_root = 0;
    if (y_root < 0) y_root = 0;
    if (x_root >= sw) x_root = sw - 1;
    if (y_root >= sh) y_root = sh - 1;

    XImage *img = XGetImage(dpy, root, x_root, y_root, 1, 1, AllPlanes, ZPixmap);
    if (img) {
        unsigned long pixel = XGetPixel(img, 0, 0);
        unsigned char r = (unsigned char)((pixel & img->red_mask) >> 16);
        unsigned char g = (unsigned char)((pixel & img->green_mask) >> 8);
        unsigned char b = (unsigned char)(pixel & img->blue_mask);
        rgb_to_hsv(r, g, b, h, s, v);
        XDestroyImage(img);
    }
}

static void servir_portapapeles_x11(const char *texto) {
    if (fork() > 0) _exit(0);

    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) _exit(1);

    Window win = XCreateSimpleWindow(dpy, DefaultRootWindow(dpy), 0, 0, 1, 1, 0, 0, 0);
    Atom clip = XInternAtom(dpy, "CLIPBOARD", False);
    Atom targets = XInternAtom(dpy, "TARGETS", False);
    Atom utf8 = XInternAtom(dpy, "UTF8_STRING", False);
    Atom text_atom = XInternAtom(dpy, "TEXT", False);

    XSetSelectionOwner(dpy, clip, win, CurrentTime);
    if (XGetSelectionOwner(dpy, clip) != win) _exit(1);

    XEvent ev;
    while (1) {
        XNextEvent(dpy, &ev);
        if (ev.type == SelectionClear) {
            break;
        } else if (ev.type == SelectionRequest) {
            XSelectionRequestEvent *req = &ev.xselectionrequest;
            XSelectionEvent resp = {
                .type = SelectionNotify,
                .display = req->display,
                .requestor = req->requestor,
                .selection = req->selection,
                .time = req->time,
                .target = req->target,
                .property = req->property
            };

            if (req->target == targets) {
                Atom supported[] = { targets, utf8, text_atom, XA_STRING };
                XChangeProperty(dpy, req->requestor, req->property, XA_ATOM, 32,
                                PropModeReplace, (unsigned char *)supported, 4);
            } else if (req->target == utf8 || req->target == text_atom || req->target == XA_STRING) {
                XChangeProperty(dpy, req->requestor, req->property, req->target, 8,
                                PropModeReplace, (unsigned char *)texto, (int)strlen(texto));
            } else {
                resp.property = None;
            }
            XSendEvent(dpy, req->requestor, False, 0, (XEvent *)&resp);
            XFlush(dpy);
        }
    }
    XCloseDisplay(dpy);
    _exit(0);
}

static int modo_picker_directo(Display *dpy, int usar_clip) {
    Window root = DefaultRootWindow(dpy);
    Cursor cursor = XCreateFontCursor(dpy, XC_crosshair);
    char hex[16] = {0};
    int capturado = 0;

    if (XGrabPointer(dpy, root, False, ButtonPressMask, GrabModeAsync,
                     GrabModeAsync, None, cursor, CurrentTime) != GrabSuccess) {
        XFreeCursor(dpy, cursor);
        return 1;
    }

    XEvent ev;
    while (1) {
        XNextEvent(dpy, &ev);
        if (ev.type == ButtonPress) {
            if (ev.xbutton.button == Button1) {
                double h = 0, s = 0, v = 0;
                leer_pixel_root(dpy, root, ev.xbutton.x_root, ev.xbutton.y_root, &h, &s, &v);
                snprintf(hex, sizeof(hex), "#%06lx", hsv_to_rgb(h, s, v));
                capturado = 1;
            }
            break;
        }
    }

    XUngrabPointer(dpy, CurrentTime);
    XFreeCursor(dpy, cursor);
    XCloseDisplay(dpy);

    if (capturado) {
        printf("%s\n", hex);
        fflush(stdout);
        if (usar_clip) servir_portapapeles_x11(hex);
        return 0;
    }
    return 1;
}

int main(int argc, char **argv) {
    int solo_picker = 0;
    int usar_clip = 1;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-p") == 0 || strcmp(argv[i], "--pick") == 0) {
            solo_picker = 1;
        } else if (strcmp(argv[i], "-n") == 0 || strcmp(argv[i], "--no-clip") == 0) {
            usar_clip = 0;
        } else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            printf("Uso: %s [-p|--pick] [-n|--no-clip]\n", argv[0]);
            return 0;
        }
    }

    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) return 1;

    if (solo_picker) {
        return modo_picker_directo(dpy, usar_clip);
    }

    int screen = DefaultScreen(dpy);
    Window root = RootWindow(dpy, screen);

    XSetWindowAttributes swa = { .background_pixel = 0x161b22 };
    Window win = XCreateWindow(dpy, root, 0, 0, WIN_W, WIN_H, 0,
                               DefaultDepth(dpy, screen), InputOutput,
                               DefaultVisual(dpy, screen), CWBackPixel, &swa);

    XStoreName(dpy, win, "Rueda de Color");
    Atom wm_delete = XInternAtom(dpy, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(dpy, win, &wm_delete, 1);

    XSizeHints *hints = XAllocSizeHints();
    hints->flags = PMinSize | PMaxSize;
    hints->min_width = hints->max_width = WIN_W;
    hints->min_height = hints->max_height = WIN_H;
    XSetWMNormalHints(dpy, win, hints);
    XFree(hints);

    XSelectInput(dpy, win, ExposureMask | KeyPressMask);
    XMapRaised(dpy, win);
    XFlush(dpy);

    Cursor cursor = XCreateFontCursor(dpy, XC_crosshair);
    XGrabPointer(dpy, root, False, ButtonPressMask | ButtonReleaseMask | PointerMotionMask,
                 GrabModeAsync, GrabModeAsync, None, cursor, CurrentTime);
    XGrabKeyboard(dpy, root, False, GrabModeAsync, GrabModeAsync, CurrentTime);

    unsigned int *pixels = malloc(WIN_W * WIN_H * sizeof(unsigned int));
    XImage *img = XCreateImage(dpy, DefaultVisual(dpy, screen), DefaultDepth(dpy, screen),
                               ZPixmap, 0, (char *)pixels, WIN_W, WIN_H, 32, 0);
    GC gc = XCreateGC(dpy, win, 0, NULL);

    double cur_h = 200.0, cur_s = 0.8, cur_v = 0.95;
    int modo_arrastre = 0; // 1: rueda, 2: barra, 3: pantalla, 4: mover ventana
    int drag_off_x = 0, drag_off_y = 0;
    Time ultimo_clic = 0;
    int ultimo_x = -100, ultimo_y = -100;
    char hex[16];

    dibujar_ui(pixels, cur_h, cur_s, cur_v);

    XEvent ev;
    int confirmar = 0;
    while (1) {
        XNextEvent(dpy, &ev);
        if (ev.type == Expose) {
            XPutImage(dpy, win, gc, img, 0, 0, 0, 0, WIN_W, WIN_H);
            unsigned long col = hsv_to_rgb(cur_h, cur_s, cur_v);
            snprintf(hex, sizeof(hex), "#%06lx", col);

            XSetForeground(dpy, gc, (cur_v > 0.5 && cur_s < 0.5) ? 0x000000 : 0xffffff);
            XDrawString(dpy, win, gc, 128, 305, hex, (int)strlen(hex));
        } else if (ev.type == ButtonPress) {
            if (ev.xbutton.button != Button1) {
                break;
            }

            // Detectar doble clic (< 300ms en radio <= 5px)
            int es_doble_clic = 0;
            if ((ev.xbutton.time - ultimo_clic) < 300 &&
                abs(ev.xbutton.x_root - ultimo_x) <= 5 &&
                abs(ev.xbutton.y_root - ultimo_y) <= 5) {
                es_doble_clic = 1;
            }
            ultimo_clic = ev.xbutton.time;
            ultimo_x = ev.xbutton.x_root;
            ultimo_y = ev.xbutton.y_root;

            Window child;
            int wx, wy;
            XTranslateCoordinates(dpy, root, win, ev.xbutton.x_root, ev.xbutton.y_root, &wx, &wy, &child);

            if (wx >= 0 && wx < WIN_W && wy >= 0 && wy < WIN_H) {
                double dist = hypot(wx - WHEEL_CX, wy - WHEEL_CY);
                if (dist <= WHEEL_R) {
                    modo_arrastre = 1;
                    cur_h = atan2(wy - WHEEL_CY, wx - WHEEL_CX) * 180.0 / M_PI;
                    if (cur_h < 0) cur_h += 360.0;
                    cur_s = dist / WHEEL_R;
                    if (es_doble_clic) { confirmar = 1; break; }
                } else if (wx >= BAR_X && wx <= BAR_X + BAR_W && wy >= BAR_Y && wy <= BAR_Y + BAR_H) {
                    modo_arrastre = 2;
                    cur_v = 1.0 - ((double)(wy - BAR_Y) / BAR_H);
                    if (es_doble_clic) { confirmar = 1; break; }
                } else if (wx >= 20 && wx <= 280 && wy >= 275 && wy <= 325) {
                    confirmar = 1;
                    break;
                } else {
                    // Arrastrar ventana desde el fondo oscuro
                    modo_arrastre = 4;
                    drag_off_x = wx;
                    drag_off_y = wy;
                }
            } else {
                // Clic fuera de la ventana: cuentagotas en cualquier pixel de pantalla
                modo_arrastre = 3;
                leer_pixel_root(dpy, root, ev.xbutton.x_root, ev.xbutton.y_root, &cur_h, &cur_s, &cur_v);
                if (es_doble_clic) { confirmar = 1; break; }
            }

            if (modo_arrastre != 4) {
                dibujar_ui(pixels, cur_h, cur_s, cur_v);
                XClearArea(dpy, win, 0, 0, WIN_W, WIN_H, True);
            }
        } else if (ev.type == MotionNotify && modo_arrastre != 0) {
            if (modo_arrastre == 4) {
                XMoveWindow(dpy, win, ev.xmotion.x_root - drag_off_x, ev.xmotion.y_root - drag_off_y);
            } else if (modo_arrastre == 3) {
                leer_pixel_root(dpy, root, ev.xmotion.x_root, ev.xmotion.y_root, &cur_h, &cur_s, &cur_v);
                dibujar_ui(pixels, cur_h, cur_s, cur_v);
                XClearArea(dpy, win, 0, 0, WIN_W, WIN_H, True);
            } else {
                Window child;
                int wx, wy;
                XTranslateCoordinates(dpy, root, win, ev.xmotion.x_root, ev.xmotion.y_root, &wx, &wy, &child);
                if (modo_arrastre == 1) {
                    double dist = hypot(wx - WHEEL_CX, wy - WHEEL_CY);
                    if (dist > WHEEL_R) dist = WHEEL_R;
                    cur_h = atan2(wy - WHEEL_CY, wx - WHEEL_CX) * 180.0 / M_PI;
                    if (cur_h < 0) cur_h += 360.0;
                    cur_s = dist / WHEEL_R;
                } else if (modo_arrastre == 2) {
                    if (wy < BAR_Y) wy = BAR_Y;
                    if (wy > BAR_Y + BAR_H) wy = BAR_Y + BAR_H;
                    cur_v = 1.0 - ((double)(wy - BAR_Y) / BAR_H);
                }
                dibujar_ui(pixels, cur_h, cur_s, cur_v);
                XClearArea(dpy, win, 0, 0, WIN_W, WIN_H, True);
            }
        } else if (ev.type == ButtonRelease) {
            modo_arrastre = 0;
        } else if (ev.type == KeyPress) {
            KeySym ks = XLookupKeysym(&ev.xkey, 0);
            if (ks == XK_Return || ks == XK_KP_Enter) {
                confirmar = 1;
                break;
            } else if (ks == XK_Escape || ks == XK_q) {
                break;
            }
        } else if (ev.type == ClientMessage && (Atom)ev.xclient.data.l[0] == wm_delete) {
            break;
        }
    }

    unsigned long final_col = hsv_to_rgb(cur_h, cur_s, cur_v);
    snprintf(hex, sizeof(hex), "#%06lx", final_col);

    XUngrabKeyboard(dpy, CurrentTime);
    XUngrabPointer(dpy, CurrentTime);
    XFreeCursor(dpy, cursor);
    XDestroyImage(img);
    XFreeGC(dpy, gc);
    XDestroyWindow(dpy, win);
    XCloseDisplay(dpy);

    if (confirmar) {
        printf("%s\n", hex);
        fflush(stdout);
        if (usar_clip) servir_portapapeles_x11(hex);
    }
    return 0;
}
