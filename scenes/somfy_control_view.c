#include "../somfy_app_i.h"
#include <gui/elements.h>

struct SomfyControlView {
    View* view;
    SomfyApp* app;
};

typedef struct {
    char name[SOMFY_TEXT_INPUT_MAX];
    uint32_t serial;
    uint32_t counter;
    bool flip;
} SomfyControlModel;

static void somfy_control_view_draw(Canvas* canvas, void* model) {
    SomfyControlModel* m = model;
    canvas_clear(canvas);

    /* Header: remote name (now unobstructed at the top). */
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str_aligned(canvas, 64, 2, AlignCenter, AlignTop, m->name);

    /* Serial in hex, counter in decimal. (Note: the Sub-GHz read screen shows
     * the counter in hex, e.g. 0x000A = 10 decimal.) */
    char line[40];
    canvas_set_font(canvas, FontSecondary);
    snprintf(line, sizeof(line), "Sn:0x%06lX  Cnt:%lu", m->serial, m->counter);
    canvas_draw_str_aligned(canvas, 64, 15, AlignCenter, AlignTop, line);

    canvas_draw_str_aligned(
        canvas,
        64,
        28,
        AlignCenter,
        AlignTop,
        m->flip ? "Up/Down FLIPPED" : "Press a button to send");
    canvas_draw_str_aligned(canvas, 64, 38, AlignCenter, AlignTop, ">  Options / Prog");

    /* Command buttons along the bottom: Up (D-pad up), My (OK), Down (D-pad
     * down). Up/Down carry triangle glyphs matching the physical keys; My is
     * filled to read as the centre/OK button. */
    const int32_t by = 49;
    const size_t bw = 40;
    const size_t bh = 14;

    canvas_draw_rframe(canvas, 1, by, bw, bh, 3);
    canvas_draw_triangle(canvas, 12, by + 9, 6, 5, CanvasDirectionBottomToTop);
    canvas_draw_str(canvas, 19, by + 10, "Up");

    canvas_draw_rframe(canvas, 87, by, bw, bh, 3);
    canvas_draw_triangle(canvas, 97, by + 5, 6, 5, CanvasDirectionTopToBottom);
    canvas_draw_str(canvas, 104, by + 10, "Down");

    canvas_draw_rbox(canvas, 44, by, bw, bh, 3);
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_str_aligned(canvas, 64, by + 7, AlignCenter, AlignCenter, "My");
    canvas_set_color(canvas, ColorBlack);
}

static bool somfy_control_view_input(InputEvent* event, void* context) {
    SomfyControlView* cv = context;
    bool consumed = false;

    if(event->type == InputTypeShort) {
        switch(event->key) {
        case InputKeyUp:
            view_dispatcher_send_custom_event(cv->app->view_dispatcher, SomfyCustomEventSendUp);
            consumed = true;
            break;
        case InputKeyDown:
            view_dispatcher_send_custom_event(cv->app->view_dispatcher, SomfyCustomEventSendDown);
            consumed = true;
            break;
        case InputKeyOk:
            view_dispatcher_send_custom_event(cv->app->view_dispatcher, SomfyCustomEventSendMy);
            consumed = true;
            break;
        case InputKeyRight:
            view_dispatcher_send_custom_event(
                cv->app->view_dispatcher, SomfyCustomEventControlOptions);
            consumed = true;
            break;
        default:
            break;
        }
    }
    /* Back is left for the view dispatcher navigation callback. */
    return consumed;
}

SomfyControlView* somfy_control_view_alloc(SomfyApp* app) {
    SomfyControlView* cv = malloc(sizeof(SomfyControlView));
    cv->app = app;
    cv->view = view_alloc();
    view_set_context(cv->view, cv);
    view_allocate_model(cv->view, ViewModelTypeLocking, sizeof(SomfyControlModel));
    view_set_draw_callback(cv->view, somfy_control_view_draw);
    view_set_input_callback(cv->view, somfy_control_view_input);
    return cv;
}

void somfy_control_view_free(SomfyControlView* cv) {
    furi_assert(cv);
    view_free(cv->view);
    free(cv);
}

View* somfy_control_view_get_view(SomfyControlView* cv) {
    furi_assert(cv);
    return cv->view;
}

void somfy_control_view_refresh(SomfyControlView* cv) {
    furi_assert(cv);
    SomfyApp* app = cv->app;
    with_view_model(
        cv->view,
        SomfyControlModel * m,
        {
            strncpy(m->name, app->current.name, SOMFY_TEXT_INPUT_MAX - 1);
            m->name[SOMFY_TEXT_INPUT_MAX - 1] = '\0';
            m->serial = app->current.serial;
            m->counter = app->current.counter;
            m->flip = app->current.flip_updown;
        },
        true);
}
