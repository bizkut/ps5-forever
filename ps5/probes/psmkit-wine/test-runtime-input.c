/* Exercise the real bounded queue and native routing without console devices. */
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <setjmp.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>
static int test_pthread_create(pthread_t *, const pthread_attr_t *, void *(*)(void *), void *);
static int test_clock_gettime(clockid_t clock, struct timespec *now);
static int test_usleep(useconds_t usecs);
static FILE *test_voice_fopen(const char *, const char *);
#define fopen test_voice_fopen
#define clock_gettime test_clock_gettime
#define usleep test_usleep
#define pthread_create test_pthread_create
#include "runtime-input.c"
#undef clock_gettime
#undef usleep
#undef fopen
#undef pthread_create

static int osk_calls, osk_open, vibration_calls, vibration_result;
static int open_diagnostic_pending, raw_diagnostic_pending, raw_diagnostic_calls;
static int aggregate_diagnostic_pending, testing_poll, poll_clock_calls;
static jmp_buf poll_done;
static int privilege_calls, phase_switch_calls;
static uint8_t motors[2];
static char logged_line[512];
static char logged_output[8192];
static const char *voice_test_setting;
static unsigned voice_setting_reads, voice_captures, voice_starts, voice_finishes, voice_discards;
static unsigned voice_warmup_requests;
static int voice_result_ready;
static struct pw_voice_result voice_result;
static char ime_initial_text[VOICE_TEXT_BYTES];
static int ime_show_result;
static int voice_fopen_errno = ENOENT;
static unsigned voice_setting_line_count, voice_hold_line_count;
static char voice_hold_line[512];
static const char *mouse_test_setting;
static unsigned mouse_setting_reads, input_start_calls;
static FILE *test_voice_fopen(const char *path, const char *mode)
{
    const char *text;
    assert(!strcmp(mode, "r"));
    if (!strcmp(path, "/data/forever/prefix/drive_c/wineps5-mouse.txt"))
    {
        mouse_setting_reads++;
        text = mouse_test_setting;
        if (!text) { errno = ENOENT; return NULL; }
    }
    else
    {
        assert(!strcmp(path, "/data/forever/prefix/drive_c/wineps5-voice.txt"));
        voice_setting_reads++;
        text = voice_test_setting;
        if (!text) { errno = voice_fopen_errno; return NULL; }
    }
    FILE *file = tmpfile();
    assert(file && fputs(text, file) >= 0);
    rewind(file);
    return file;
}
static int test_pthread_create(pthread_t *thread, const pthread_attr_t *attr,
                               void *(*start)(void *), void *arg)
{
    (void)thread;
    assert(!attr && start == poll_devices && !arg);
    input_start_calls++;
    return EAGAIN; /* Exercise startup without creating an unbounded device worker. */
}
static int test_clock_gettime(clockid_t clock, struct timespec *now)
{
    if (!testing_poll) return clock_gettime(clock, now);
    assert(clock == CLOCK_MONOTONIC);
    *now = (struct timespec){.tv_sec = poll_clock_calls++ ? 10 : 0};
    return 0;
}
static int test_usleep(useconds_t usecs)
{
    if (!testing_poll) return usleep(usecs);
    assert(usecs == 4000);
    longjmp(poll_done, 1);
}
int input_open(int *status) { *status = 0; return 1; }
const char *input_describe(void) { return "host test"; }
int input_pad_handle(void) { return 7; }
unsigned input_keyboard_diagnostic_count(void) { return 1; }
void input_take_pad_order_stats(unsigned *multi, unsigned *reordered) { *multi = *reordered = 0; }
int input_take_keyboard_open_diagnostic(unsigned slot, struct input_keyboard_open_diagnostic *out)
{
    assert(!slot);
    if (!open_diagnostic_pending) return 0;
    open_diagnostic_pending = 0;
    *out = (struct input_keyboard_open_diagnostic){100, 77, 100, 1, 1};
    return 1;
}
int input_take_keyboard_diagnostics(unsigned index, struct input_keyboard_diagnostics *out)
{
    assert(!index);
    if (!aggregate_diagnostic_pending) return 0;
    aggregate_diagnostic_pending = 0;
    *out = (struct input_keyboard_diagnostics){
        .handle = 100, .user = 77, .device_index = 1, .param_null = 1,
        .reads = 10, .rc_nonzero = 2, .last_rc = -3, .connected = 8,
        .byte8_nonzero = 1, .last_byte8 = 0xa5, .length_nonzero = 4, .max_length = 2,
        .usage_nonzero = 11, .queue_reads = 12, .queue_errors = 3, .last_queue_rc = -4,
        .queue_records = 9, .queue_connected = 7, .queue_usage_nonzero = 6,
    };
    return 1;
}
int input_take_keyboard_activity(unsigned *index, unsigned *length)
{ (void)index; (void)length; return 0; }
int input_take_keyboard_raw_diagnostic(unsigned slot, unsigned source, unsigned *ordinal,
                                       int *handle, uint8_t state[INPUT_KEYBOARD_STATE_BYTES])
{
    assert(!slot);
    raw_diagnostic_calls++;
    if (source != INPUT_KEYBOARD_DIAGNOSTIC_STATE || !raw_diagnostic_pending) return 0;
    raw_diagnostic_pending = 0;
    *ordinal = 1;
    *handle = 100;
    for (unsigned i = 0; i < INPUT_KEYBOARD_STATE_BYTES; i++) state[i] = i;
    return 1;
}
int input_keyboard_set_process_privilege(void) { privilege_calls++; return 123; }
void input_keyboard_request_zero_param_phase(void) { phase_switch_calls++; }
int scePadSetVibration(int handle, const void *value)
{
    assert(handle == 7);
    memcpy(motors, value, sizeof(motors));
    vibration_calls++;
    return vibration_result;
}
void input_poll(void (*handler)(const struct input_event *, void *), void *context)
{ (void)handler; (void)context; }
int ime_start(int id) { assert(id == 1); osk_calls++; return 0; }
int ime_resume(int id) { assert(id == 1); osk_calls++; osk_open = 1; return 0; }
int ime_is_open(void) { return osk_open; }
int ime_poll(struct ime_edit *edit) { (void)edit; return 0; }
int ime_show_text(int id, const char *text)
{
    assert(id == 1);
    snprintf(ime_initial_text, sizeof(ime_initial_text), "%s", text);
    osk_calls++;
    if (ime_show_result) return ime_show_result;
    osk_open = 1; return 0;
}
size_t ime_copy_text(char *text, size_t size)
{
    int length = snprintf(text, size, "%s", ime_initial_text);
    assert(length >= 0 && (size_t)length < size);
    return length;
}
void pw_voice_capture(int id) { assert(id == 1); voice_captures++; }
void pw_voice_start(void) { voice_starts++; }
void pw_voice_finish(void) { voice_finishes++; }
void pw_voice_discard(void) { voice_discards++; }
void voice_overlay_vk_request_warmup(void) { voice_warmup_requests++; }
int pw_voice_poll(struct pw_voice_result *out)
{
    if (!voice_result_ready) return 0;
    *out = voice_result; voice_result_ready = 0; return 1;
}
void io_log(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vsnprintf(logged_line, sizeof(logged_line), format, args);
    va_end(args);
    if (strstr(logged_line, "voice setting path=") == logged_line) voice_setting_line_count++;
    if (strstr(logged_line, "voice hold enabled=") == logged_line)
    {
        voice_hold_line_count++;
        snprintf(voice_hold_line, sizeof(voice_hold_line), "%s", logged_line);
    }
    if (testing_poll)
    {
        size_t length = strlen(logged_output);
        int written = snprintf(logged_output + length, sizeof(logged_output) - length,
                               "%s\n", logged_line);
        assert(written >= 0 && (size_t)written < sizeof(logged_output) - length);
    }
}
static int text_events;
static void count_text(const struct pointer_event *pointer_event, void *context)
{
    (void)context;
    if (pointer_event->kind == POINTER_TEXT) text_events++;
}
static int escape_down, escape_up;
static void count_shortcuts(const struct pointer_event *pointer_event, void *context)
{
    (void)context;
    if (pointer_event->kind == POINTER_TEXT) text_events++;
    else if (pointer_event->kind == POINTER_KEY && pointer_event->code == 0x29)
    {
        if (pointer_event->down) escape_down++;
        else escape_up++;
    }
}
static int cursor_shown, cursor_open = 0;
static const uint32_t *shown_image;
static int shown_hotspot_x, shown_hotspot_y, shown_x, shown_y;
int wsi_videoout_cursor_set(const uint32_t *image, int hotspot_x, int hotspot_y)
{
    if (!cursor_open) return 1;
    shown_image = image;
    shown_hotspot_x = hotspot_x;
    shown_hotspot_y = hotspot_y;
    cursor_shown = 1;
    return 0;
}
int wsi_videoout_cursor_position(int x, int y, int space_width, int space_height)
{
    assert(space_width == PS5_DESKTOP_WIDTH && space_height == PS5_DESKTOP_HEIGHT);
    shown_x = x; shown_y = y;
    return 0;
}
int wsi_videoout_cursor_disable(void)
{
    if (!cursor_open) return 1;
    cursor_shown = 0;
    return 0;
}

static void test_keyboard_logging(void)
{
    pad_sample = (struct input_event){.kind = INPUT_PAD,
        .lx = 128, .ly = 128, .rx = 128, .ry = 128};
    open_diagnostic_pending = raw_diagnostic_pending = aggregate_diagnostic_pending = 1;
    atomic_store(&stat_queued, 7);
    atomic_store(&stat_read, 5);
    atomic_store(&stat_resets, 2);
    testing_poll = 1;
    if (!setjmp(poll_done)) poll_devices(NULL);
    testing_poll = 0;
    assert(!open_diagnostic_pending && !aggregate_diagnostic_pending);
    assert(raw_diagnostic_pending && !raw_diagnostic_calls);
    assert(strstr(logged_output, "title keyboard diagnostic=open slot=0 user=77 index=1"));
    assert(strstr(logged_output, "param=null rc=0x64 handle=0x64"));
    assert(strstr(logged_output, "title input window_s=10 queued=7 read=5 resets=2"));
    assert(strstr(logged_output, "privilege=pre calls=10 rc_nonzero=2"));
    assert(strstr(logged_output, "connected=8 byte8_nonzero=1 last_byte8=0xa5"));
    assert(strstr(logged_output, "length_nonzero=4 max_length=2 usage_nonzero=11"));
    assert(strstr(logged_output, "privilege=pre calls=12 errors=3"));
    assert(strstr(logged_output, "records=9 connected=7 usage_nonzero=6"));
    assert(strstr(logged_output, "diagnostic=privilege"));
    assert(!strstr(logged_output, "raw96"));
    assert(!strstr(logged_output, "bytes="));
    assert(!strstr(logged_output, "00010203"));
    assert(!strstr(logged_output, "5e5f"));
    assert(!strstr(logged_output, "usage="));
    assert(!strstr(logged_output, "modifiers="));
    atomic_store(&stat_queued, 0);
    atomic_store(&stat_read, 0);
}

static void *publish_cursor_shapes(void *unused)
{
    union {
        struct ps5_desktop_cursor_shape shape;
        unsigned char bytes[PS5_DESKTOP_MAX_MESSAGE];
    } message = {.shape = {.header = {PS5_DESKTOP_CURSOR_SHAPE, sizeof(message.shape) + 16},
        .width = 2, .height = 2, .hotspot_x = 1, .hotspot_y = 1, .visible = 1}};
    (void)unused;
    for (unsigned i = 0; i < 4096; i++)
    {
        for (unsigned pixel = 0; pixel < 4; pixel++) message.shape.pixels[pixel] = 0xff000000u | i;
        assert(pw_title_set_cursor(&message, message.shape.header.size));
    }
    return NULL;
}

static void test_cursor_shapes(void)
{
    static uint32_t slots[2 * CURSOR_SLOT_BYTES / sizeof(uint32_t)];
    union {
        struct ps5_desktop_cursor_shape shape;
        unsigned char bytes[PS5_DESKTOP_MAX_MESSAGE];
    } message = {.shape = {.header = {PS5_DESKTOP_CURSOR_SHAPE, 0},
        .width = 2, .height = 2, .hotspot_x = 1, .hotspot_y = 1, .visible = 1}};
    uint32_t *pixels = message.shape.pixels;
    uint64_t t = 1000000000000000ull;
    const uint32_t *first_image;
    cursor_image = slots;
    cursor_build_image(slots);
    cursor_open = 1;
    pointer_set_position(200, 300);
    pixels[0] = 0xffff0000; pixels[1] = 0xff00ff00;
    pixels[2] = 0xff0000ff; pixels[3] = 0xffffffff;
    message.shape.header.size = sizeof(message.shape) + 4 * sizeof(uint32_t);
    assert(pw_title_set_cursor(&message, message.shape.header.size));
    cursor_update(t);
    assert(cursor_shown && shown_hotspot_x == 2 && shown_hotspot_y == 2);
    assert(shown_x == 200 && shown_y == 300); /* position remains the click hotspot */
    /* The VideoOut cursor plane takes Windows ARGB unchanged (WoW's dumped
     * gauntlet has a red-brown cuff, which showed red only without a swap). */
    assert(shown_image[0] == 0xffff0000 && shown_image[1] == 0xffff0000);
    assert(shown_image[2] == 0xff00ff00 && shown_image[2 * 64] == 0xff0000ff);
    assert(!shown_image[4] && !shown_image[4 * 64]);
    first_image = shown_image;
    assert(pw_title_set_cursor(&message, message.shape.header.size));
    cursor_update(t);
    assert(shown_image == first_image); /* republishing identical pixels needs no plane write */
    pixels[0] = 0xff123456;
    assert(pw_title_set_cursor(&message, message.shape.header.size));
    assert(first_image[0] == 0xffff0000); /* receiver cannot touch live direct memory */
    cursor_open = 0;
    cursor_update(t + 1);
    assert(shown_image == first_image && first_image[0] == 0xffff0000);
    cursor_open = 1;
    cursor_update(t + 1);
    assert(shown_image != first_image && shown_image[0] == 0xff123456);
    pixels[0] = 0xffabcdef;
    assert(pw_title_set_cursor(&message, message.shape.header.size));
    cursor_update(t + 2);
    assert(shown_image == first_image && shown_image[0] == 0xffabcdef);
    /* Clamp the integer scale, not the image edges or the hotspot. */
    message.shape.width = 33; message.shape.height = 64;
    message.shape.hotspot_x = 32; message.shape.hotspot_y = 63;
    message.shape.header.size = sizeof(message.shape) + 33 * 64 * 4;
    for (unsigned i = 0; i < 33 * 64; i++) pixels[i] = 0xff000000u | i;
    assert(pw_title_set_cursor(&message, message.shape.header.size));
    cursor_update(t + 3);
    assert(shown_hotspot_x == 32 && shown_hotspot_y == 63);
    assert(shown_image[63 * 64 + 32] == pixels[33 * 64 - 1]);
    assert(!shown_image[33]);
    assert(!pw_title_set_cursor(&message, message.shape.header.size - 1));
    message.shape.width = 65;
    assert(!pw_title_set_cursor(&message, message.shape.header.size));
    message.shape.width = 33;
    message.shape.header.type = 0xf000;
    assert(!pw_title_set_cursor(&message, message.shape.header.size));
    message.shape = (struct ps5_desktop_cursor_shape){.header = {PS5_DESKTOP_CURSOR_SHAPE, sizeof(message.shape)}};
    assert(pw_title_set_cursor(&message, sizeof(message.shape)));
    cursor_update(t + 4);
    assert(!cursor_shown);
    pointer_set_position(201, 300);
    cursor_update(t + 5);
    assert(!cursor_shown); /* motion cannot override app hide / mouselook */
    message.shape = (struct ps5_desktop_cursor_shape){
        .header = {PS5_DESKTOP_CURSOR_SHAPE, sizeof(message.shape) + 4},
        .width = 1, .height = 1, .visible = 1};
    assert(pw_title_set_cursor(&message, message.shape.header.size));
    cursor_update(t + 6);
    assert(cursor_shown);
    cursor_update(t + 3000006);
    assert(!cursor_shown); /* shape changes preserve the idle protection */
    pointer_set_position(202, 300);
    cursor_update(t + 3000007);
    assert(cursor_shown);
    {
        pthread_t publisher;
        message.shape = (struct ps5_desktop_cursor_shape){
            .header = {PS5_DESKTOP_CURSOR_SHAPE, sizeof(message.shape) + 16},
            .width = 2, .height = 2, .hotspot_x = 1, .hotspot_y = 1, .visible = 1};
        for (unsigned i = 0; i < 4; i++) pixels[i] = 0xff000000u;
        assert(pw_title_set_cursor(&message, message.shape.header.size));
        assert(!pthread_create(&publisher, NULL, publish_cursor_shapes, NULL));
        for (unsigned i = 0; i < 4096; i++)
        {
            cursor_update(t + 3000008 + i);
            assert(shown_hotspot_x == 2 && shown_hotspot_y == 2);
            for (unsigned y = 0; y < 4; y++)
                for (unsigned x = 0; x < 4; x++)
                    assert(shown_image[y * 64 + x] == shown_image[0]);
            assert(!shown_image[4]);
        }
        assert(!pthread_join(publisher, NULL));
        cursor_update(t + 3005000);
        assert(shown_image[0] == (0xff000000u | 4095));
    }
    cursor_image = NULL;
}

static void expect_voice(unsigned flags, unsigned erase, const char *value)
{
    union ps5_title_input event;
    uint16_t expected[VOICE_TEXT_UNITS];
    unsigned length = voice_utf16(value, expected, VOICE_TEXT_UNITS);
    assert(pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
    assert(event.header.type == PS5_DESKTOP_VOICE_EDIT);
    struct ps5_desktop_voice_edit *edit = (void *)&event;
    assert(edit->flags == flags && edit->erase == erase && edit->length == length);
    assert(!memcmp(edit->text, expected, length * sizeof(*expected)));
}
static void expect_mouse(unsigned kind, unsigned button, int down, int x, int y, int wheel)
{
    union ps5_title_input event;
    assert(pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
    assert(event.header.type == PS5_DESKTOP_MOUSE);
    assert(event.mouse.kind == (kind | PS5_TITLE_MOUSE_RELATIVE));
    if (kind == PS5_DESKTOP_MOUSE_BUTTON)
        assert(event.mouse.button == button && (int)event.mouse.down == down);
    if (kind == PS5_DESKTOP_MOUSE_MOVE) assert(event.mouse.x == x && event.mouse.y == y);
    if (kind == PS5_DESKTOP_MOUSE_WHEEL) assert(!event.mouse.wheel_x && event.mouse.wheel_y == wheel);
}
static void expect_no_input(void)
{
    union ps5_title_input event;
    assert(!pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
}

static void test_voice_routing(void)
{
    const unsigned chord = PAD_L3 | PAD_R3;
    struct input_event pad = {.kind = INPUT_PAD, .connected = 1, .code = chord,
        .lx = 128, .ly = 128, .rx = 128, .ry = 128};
    union ps5_title_input event;
    uint64_t now = input_now_us() + 400000000;
    while (pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0)) {}
    pointer_init(PS5_DESKTOP_WIDTH, PS5_DESKTOP_HEIGHT);
    user = 1;
    voice_hold = (struct voice_hold){0};
    voice_pending = (struct voice_pending){0};
    voice_setting_logged = 0;
    voice_setting_line_count = voice_hold_line_count = 0;
    voice_test_setting = "voice=on";
    osk_open = 0;
    unsigned reads = voice_setting_reads, captures = voice_captures, discards = voice_discards;
    unsigned warmups = voice_warmup_requests;
    int osk_before = osk_calls;
    route_pad(&pad, now, NULL);
    assert(voice_captures == captures + 1 && voice_setting_reads == reads + 1);
    assert(voice_warmup_requests == warmups + 1); /* Warm during deferral, not at visibility. */
    assert(!pw_title_voice_overlay()); /* Deferring a press is not recording. */
    assert(voice_setting_line_count == 1 && voice_setting_rc == 0);
    assert(strstr(logged_line, "voice setting path=/data/forever/prefix/drive_c/wineps5-voice.txt rc=0"));
    expect_no_input();
    route_pad(&pad, now + 380000, NULL); /* Still held, short of the hold delay. */
    assert(!voice_starts && !pw_title_voice_overlay());
    /* A physical release at 380 ms stays a tap although the debounced
     * release lands after the 400 ms hold delay. */
    pad.code = 0;
    route_pad(&pad, now + 380000, NULL);
    route_pad(&pad, now + 410000, NULL);
    assert(!voice_starts && osk_calls == osk_before);
    route_pad(&pad, now + 420000, NULL);
    assert(!voice_starts && !voice_finishes && voice_discards == discards + 1);
    assert(osk_calls == osk_before + 1 && osk_open); /* A light tap opens the keyboard. */
    assert(voice_hold_line_count == 1);
    assert(!strcmp(voice_hold_line, "voice hold enabled=1 result=tap held_ms=380 max_move=0 setting_rc=0"));
    assert(!strcmp(logged_line, "title pad chord action=osk"));
    expect_no_input(); /* Neither a click nor the thumb buttons reach WoW. */
    osk_open = 0;
    /* Holding past the delay records; the touchpad stays a free pointer. */
    pad.code = chord;
    route_pad(&pad, now + 500000, NULL);
    route_pad(&pad, now + 900000, NULL);
    assert(voice_starts == 1);
    unsigned overlay_session = pw_title_voice_overlay();
    assert(overlay_session);
    voice_tick(now + 900000);
    expect_voice(PS5_DESKTOP_VOICE_ENTER_BEFORE, 0, "");
    pad.touches = 1; pad.touch_id = 4; pad.touch_x = pad.touch_y = 100;
    route_pad(&pad, now + 950000, NULL);
    pad.touch_x = 110;
    route_pad(&pad, now + 951000, NULL);
    expect_mouse(PS5_DESKTOP_MOUSE_MOVE, 0, 0, 20, 0, 0);
    pad.touches = 0;
    route_pad(&pad, now + 951500, NULL);
    /* A one-sample chord flicker does not end the recording. */
    pad.code = PAD_L3;
    route_pad(&pad, now + 952000, NULL);
    pad.code = chord;
    route_pad(&pad, now + 953000, NULL);
    assert(voice_hold.phase == VOICE_RECORDING);
    expect_no_input();
    assert(pw_title_voice_overlay() == overlay_session);
    assert(voice_setting_line_count == 1); /* First-press path log is lifetime-once. */
    voice_result = (struct pw_voice_result){.text = "hello"};
    voice_result_ready = 1; voice_tick(now + 901000);
    expect_voice(0, 0, "hello");
    /* Saturation and lock contention retain the desired edit and mirror.
     * Hardware queue overflow/reset cannot evict any admitted voice batch. */
    union ps5_title_input empty;
    struct ps5_desktop_voice_edit *batch = (void *)&empty;
    memset(batch, 0, sizeof(*batch));
    batch->header = (struct ps5_desktop_header){PS5_DESKTOP_VOICE_EDIT, sizeof(*batch)};
    for (unsigned i = 0; i < VOICE_QUEUE_SIZE; i++) assert(voice_admit(batch));
    voice_result = (struct pw_voice_result){.text = "helloworld"};
    voice_result_ready = 1; voice_tick(now + 902000);
    assert(voice_dirty && voice_typed_length == 5 && voice_count == VOICE_QUEUE_SIZE);
    struct ps5_desktop_key hardware = {{PS5_DESKTOP_KEY, sizeof(hardware)}, 4, 1, 0};
    for (unsigned i = 0; i <= INPUT_QUEUE_SIZE; i++) enqueue(&hardware);
    assert(voice_count == VOICE_QUEUE_SIZE);
    assert(pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0) && event.header.type == PS5_TITLE_INPUT_RESET);
    expect_voice(0, 0, "");
    pthread_mutex_lock(&input_lock);
    voice_tick(now + 903000);
    assert(voice_dirty && voice_typed_length == 5);
    pthread_mutex_unlock(&input_lock);
    voice_tick(now + 904000);
    assert(!voice_dirty && voice_typed_length == 10);
    for (unsigned i = 1; i < VOICE_QUEUE_SIZE; i++) expect_voice(0, 0, "");
    expect_voice(0, 0, "world");
    while (pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0)) {}
    osk_before = osk_calls;
    pad.code = 0; route_pad(&pad, now + 1000000, NULL);
    assert(!voice_finishes && pw_title_voice_overlay()); /* Debouncing the release. */
    route_pad(&pad, now + 1040000, NULL);
    assert(voice_finishes == 1);
    assert(osk_calls == osk_before); /* Ending a dictation never opens the keyboard. */
    assert(!strcmp(voice_hold_line, "voice hold enabled=1 result=record held_ms=500 max_move=0 setting_rc=0"));
    assert(!pw_title_voice_overlay()); /* Release hides before final text admission. */
    voice_result = (struct pw_voice_result){.final = 1, .text = "help"};
    voice_result_ready = 1; voice_tick(now + 1041000);
    expect_voice(0, 7, "p");
    assert(voice_pending.active);
    assert(!pw_title_voice_overlay()); /* Pending text is never a visible cue. */
    pad.code = PAD_R1; route_pad(&pad, now + 1042000, NULL);
    voice_tick(now + 1042000);
    expect_voice(PS5_DESKTOP_VOICE_ESCAPE_BEFORE | PS5_DESKTOP_VOICE_ENTER_BEFORE, 0, "/s help");
    ime_show_result = -1;
    pad.code = PAD_SQUARE; route_pad(&pad, now + 1043000, NULL);
    voice_tick(now + 1043000);
    assert(!voice_ime && !osk_open && voice_pending.active && voice_pending.prefix == 1);
    pad.code = 0; route_pad(&pad, now + 1043100, NULL);
    ime_show_result = 0;
    pad.code = PAD_SQUARE; route_pad(&pad, now + 1043200, NULL);
    voice_tick(now + 1043200);
    assert(voice_ime && osk_open && !strcmp(ime_initial_text, "/s help"));
    struct ime_edit capacity_edit = {.length = VOICE_TEXT_UNITS};
    memset(ime_initial_text, 'a', VOICE_TEXT_UNITS);
    assert(!pw_title_voice_overlay());
    ime_initial_text[VOICE_TEXT_UNITS] = 0;
    route_ime(&capacity_edit); voice_tick(now + 1043300);
    expect_voice(0, 7, ime_initial_text);
    assert(voice_typed_length == VOICE_TEXT_UNITS);
    memcpy(ime_initial_text + VOICE_TEXT_UNITS - 2, "\xf0\x9f\x98\x80", 5);
    route_ime(&capacity_edit); voice_tick(now + 1043400);
    expect_voice(0, 2, "\xf0\x9f\x98\x80");
    assert(voice_typed_length == VOICE_TEXT_UNITS && voice_typed[511] == 0xde00);
    strcpy(ime_initial_text, "/s help");
    route_ime(&capacity_edit); voice_tick(now + 1043500);
    expect_voice(0, 511, "/s help");
    strcpy(ime_initial_text, "/s hel!");
    struct ime_edit edit = {.erase = 1, .length = 1, .text = {'!'}, .enter = 1};
    route_ime(&edit); voice_tick(now + 1044000);
    expect_voice(PS5_DESKTOP_VOICE_ENTER_AFTER, 1, "!");
    assert(!voice_chat_open && !voice_ime);
    osk_open = 0;
    pad.code = 0; route_pad(&pad, now + 1100000, NULL);
    pad.code = chord; route_pad(&pad, now + 1200000, NULL);
    route_pad(&pad, now + 1600000, NULL); voice_tick(now + 1600000);
    expect_voice(PS5_DESKTOP_VOICE_ENTER_BEFORE, 0, "");
    voice_result = (struct pw_voice_result){.final = 1, .muted = 1};
    voice_result_ready = 1; voice_tick(now + 1601000);
    expect_voice(PS5_DESKTOP_VOICE_ESCAPE_AFTER, 0, "");
    assert(!voice_pending.active && !voice_chat_open && voice_pulses == 3);
    assert(!pw_title_voice_overlay()); /* A failed/muted session does not leave the cue visible. */
    pad.code = 0; route_pad(&pad, now + 1700000, NULL);
    route_pad(&pad, now + 1740000, NULL);
    /* A physical key takes over a live draft: no stale voice mutation or
     * Escape is allowed to clobber the user's text, including queued edits. */
    pad.code = chord; route_pad(&pad, now + 1800000, NULL);
    route_pad(&pad, now + 2200000, NULL); voice_tick(now + 2200000);
    expect_voice(PS5_DESKTOP_VOICE_ENTER_BEFORE, 0, "");
    voice_result = (struct pw_voice_result){.text = "hello"};
    voice_result_ready = 1; voice_tick(now + 2201000);
    assert(voice_count == 1);
    struct input_event key = {.kind = INPUT_KEY, .code = 0x2a, .down = 1};
    on_input(&key, NULL);
    assert(!voice_chat_open && !voice_pending.active);
    assert(!pw_title_voice_overlay()); /* Physical keyboard takeover hides immediately. */
    assert(pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
    assert(event.header.type == PS5_DESKTOP_KEY && event.key.usage == 0x2a);
    expect_no_input();
    key.down = 0; on_input(&key, NULL);
    assert(pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0) && !event.key.down);
    osk_before = osk_calls;
    pad.code = 0; route_pad(&pad, now + 2300000, NULL);
    route_pad(&pad, now + 2340000, NULL);
    assert(osk_calls == osk_before);
    /* With voice on, a touchpad press is an immediate left click and drag:
     * the touchpad no longer reads the setting or defers anything. */
    reads = voice_setting_reads; captures = voice_captures;
    pad.touches = 1; pad.touch_id = 7; pad.touch_x = pad.touch_y = 100;
    pad.code = PAD_TOUCHPAD; route_pad(&pad, now + 2400000, NULL);
    expect_mouse(PS5_DESKTOP_MOUSE_BUTTON, PS5_DESKTOP_BUTTON_LEFT, 1, 0, 0, 0);
    pad.touch_x = 181; route_pad(&pad, now + 2500000, NULL);
    expect_mouse(PS5_DESKTOP_MOUSE_MOVE, 0, 0, 162, 0, 0);
    pad.code = 0; pad.touches = 0; route_pad(&pad, now + 2501000, NULL);
    expect_mouse(PS5_DESKTOP_MOUSE_BUTTON, PS5_DESKTOP_BUTTON_LEFT, 0, 0, 0, 0);
    expect_no_input();
    assert(voice_setting_reads == reads && voice_captures == captures);
    /* Voice disabled: a long chord hold still opens the keyboard. */
    voice_test_setting = "voice=off";
    unsigned starts = voice_starts;
    osk_before = osk_calls;
    pad.code = chord; route_pad(&pad, now + 2600000, NULL);
    route_pad(&pad, now + 3600000, NULL);
    assert(voice_starts == starts && voice_captures == captures);
    pad.code = 0; route_pad(&pad, now + 3600000, NULL);
    route_pad(&pad, now + 3640000, NULL);
    assert(osk_calls == osk_before + 1);
    assert(!strcmp(voice_hold_line, "voice hold enabled=0 result=passthrough held_ms=1000 max_move=0 setting_rc=0"));
    osk_open = 0; voice_test_setting = NULL;
    /* The errno diagnostics distinguish a game-parent open failure from
     * a valid voice=off file, without exposing any setting file content. */
    voice_setting_logged = 0;
    voice_fopen_errno = EACCES;
    pad.code = chord; route_pad(&pad, now + 3700000, NULL);
    assert(voice_setting_rc == EACCES && voice_setting_line_count == 2);
    assert(strstr(logged_line, "voice setting path="));
    pad.code = 0; route_pad(&pad, now + 3701000, NULL);
    route_pad(&pad, now + 3741000, NULL);
    assert(osk_calls == osk_before + 2);
    assert(strstr(voice_hold_line, "voice hold enabled=0 result=passthrough held_ms=1 max_move=0 setting_rc="));
    osk_open = 0;
    expect_no_input();
    int setting_rc = -1;
    voice_fopen_errno = ENOENT;
    assert(!voice_enabled(&setting_rc) && setting_rc == ENOENT);
}

/* Touchpad gestures in the game: a short, still two-finger tap is a right
 * click, two fingers swiping vertically scroll, one finger moves, and a
 * press is a left click with any number of fingers. */
static void test_touchpad_gestures(void)
{
    struct input_event pad = {.kind = INPUT_PAD, .connected = 1,
        .lx = 128, .ly = 128, .rx = 128, .ry = 128};
    union ps5_title_input event;
    uint64_t now = input_now_us() + 900000000;
    while (pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0)) {}
    pointer_init(PS5_DESKTOP_WIDTH, PS5_DESKTOP_HEIGHT);
    voice_test_setting = "voice=on";
    unsigned reads = voice_setting_reads;
    touch_active = 0; touch_session.active = 0;

    /* Two-finger tap: the second finger lands a moment after the first. */
    pad.touches = 1; pad.touch_id = 1; pad.touch_x = 500; pad.touch_y = 400;
    route_pad(&pad, now, NULL);
    pad.touches = 2; pad.touch_x = 503; pad.touch_y = 402;
    route_pad(&pad, now + 10000, NULL);
    route_pad(&pad, now + 10000, NULL); /* The poll loop replays the cached sample. */
    /* One finger lifts first: the click comes as the two-finger phase ends,
     * and the remaining finger's wobble while settling does not move. */
    pad.touches = 1; pad.touch_id = 2; pad.touch_x = 700;
    route_pad(&pad, now + 110000, NULL);
    expect_mouse(PS5_DESKTOP_MOUSE_BUTTON, PS5_DESKTOP_BUTTON_RIGHT, 1, 0, 0, 0);
    expect_mouse(PS5_DESKTOP_MOUSE_BUTTON, PS5_DESKTOP_BUTTON_RIGHT, 0, 0, 0, 0);
    expect_no_input();
    pad.touch_x = 706; route_pad(&pad, now + 115000, NULL);
    expect_no_input();
    pad.touches = 0;
    route_pad(&pad, now + 120000, NULL);
    route_pad(&pad, now + 130000, NULL); /* Only once per touch. */
    expect_no_input();

    /* Move with one finger, then tap a second finger beside it without
     * lifting the first: a right click where the cursor rests, and the
     * first finger moves the cursor again once the tap has settled. */
    pad.touches = 1; pad.touch_id = 10; pad.touch_x = 500; pad.touch_y = 400;
    route_pad(&pad, now + 600000, NULL);
    pad.touch_x = 560; route_pad(&pad, now + 650000, NULL);
    expect_mouse(PS5_DESKTOP_MOUSE_MOVE, 0, 0, 120, 0, 0);
    pad.touch_x = 600; route_pad(&pad, now + 1000000, NULL);
    expect_mouse(PS5_DESKTOP_MOUSE_MOVE, 0, 0, 80, 0, 0);
    pad.touches = 2; pad.touch_x = 601; /* Second finger lands; the first rests. */
    route_pad(&pad, now + 1100000, NULL);
    expect_no_input();
    pad.touches = 1; pad.touch_x = 602; /* Second finger lifts. */
    route_pad(&pad, now + 1200000, NULL);
    expect_mouse(PS5_DESKTOP_MOUSE_BUTTON, PS5_DESKTOP_BUTTON_RIGHT, 1, 0, 0, 0);
    expect_mouse(PS5_DESKTOP_MOUSE_BUTTON, PS5_DESKTOP_BUTTON_RIGHT, 0, 0, 0, 0);
    expect_no_input();
    pad.touch_x = 610; route_pad(&pad, now + 1250000, NULL); /* Still settling. */
    expect_no_input();
    pad.touch_x = 620; route_pad(&pad, now + 1300000, NULL);
    expect_mouse(PS5_DESKTOP_MOUSE_MOVE, 0, 0, 20, 0, 0);
    /* A second-finger touch longer than a tap is not a click. */
    pad.touches = 2; route_pad(&pad, now + 1400000, NULL);
    pad.touches = 1; route_pad(&pad, now + 1400000 + TOUCH_TAP_US + 1, NULL);
    pad.touches = 0; route_pad(&pad, now + 1800000, NULL);
    expect_no_input();

    /* A one-finger tap does nothing: only a press clicks. */
    pad.touches = 1; pad.touch_id = 3; pad.touch_x = 500; pad.touch_y = 400;
    route_pad(&pad, now + 1850000, NULL);
    pad.touches = 0; route_pad(&pad, now + 1860000, NULL);
    expect_no_input();

    /* A two-finger rest longer than a tap is not a click. */
    pad.touches = 2; pad.touch_id = 4;
    route_pad(&pad, now + 1900000, NULL);
    pad.touches = 0; route_pad(&pad, now + 1900000 + TOUCH_TAP_US + 1, NULL);
    expect_no_input();

    /* Two fingers moving more than the tap slop, short of a detent: neither. */
    pad.touches = 2; pad.touch_id = 5; pad.touch_x = 500; pad.touch_y = 400;
    route_pad(&pad, now + 3000000, NULL);
    pad.touch_x = 545;
    route_pad(&pad, now + 3010000, NULL);
    pad.touches = 0; route_pad(&pad, now + 3050000, NULL);
    expect_no_input();

    /* Two-finger swipe: fingers moving up scroll down, one detent per
     * TOUCH_SCROLL_UNITS, remainder kept; no cursor motion, no click. */
    pad.touches = 2; pad.touch_id = 6; pad.touch_x = 500; pad.touch_y = 600;
    route_pad(&pad, now + 4000000, NULL);
    pad.touch_y = 560; route_pad(&pad, now + 4010000, NULL);
    expect_no_input();
    pad.touch_y = 470; route_pad(&pad, now + 4020000, NULL);
    expect_mouse(PS5_DESKTOP_MOUSE_WHEEL, 0, 0, 0, 0, -120);
    expect_mouse(PS5_DESKTOP_MOUSE_WHEEL, 0, 0, 0, 0, -120);
    expect_no_input();
    pad.touch_y = 520; route_pad(&pad, now + 4030000, NULL); /* -10 + 50: no detent yet. */
    expect_no_input();
    pad.touch_y = 540; route_pad(&pad, now + 4040000, NULL);
    expect_mouse(PS5_DESKTOP_MOUSE_WHEEL, 0, 0, 0, 0, 120);
    /* The finger left behind does not move the cursor; no tap on lift. */
    pad.touches = 1; pad.touch_x = 600; route_pad(&pad, now + 4050000, NULL);
    pad.touch_x = 650; route_pad(&pad, now + 4060000, NULL);
    pad.touches = 0; route_pad(&pad, now + 4070000, NULL);
    expect_no_input();

    /* One finger moves the cursor as before. */
    pad.touches = 1; pad.touch_id = 7; pad.touch_x = 500; pad.touch_y = 400;
    route_pad(&pad, now + 5000000, NULL);
    pad.touch_x = 505; pad.touch_y = 390; route_pad(&pad, now + 5010000, NULL);
    expect_mouse(PS5_DESKTOP_MOUSE_MOVE, 0, 0, 10, -20, 0);
    pad.touches = 0; route_pad(&pad, now + 5020000, NULL);
    expect_no_input();

    /* A two-finger press is a left click and drag, never a tap or scroll. */
    pad.touches = 2; pad.touch_id = 8; pad.touch_x = 500; pad.touch_y = 400;
    pad.code = PAD_TOUCHPAD; route_pad(&pad, now + 6000000, NULL);
    expect_mouse(PS5_DESKTOP_MOUSE_BUTTON, PS5_DESKTOP_BUTTON_LEFT, 1, 0, 0, 0);
    pad.touch_y = 300; route_pad(&pad, now + 6010000, NULL);
    expect_mouse(PS5_DESKTOP_MOUSE_MOVE, 0, 0, 0, -200, 0);
    pad.code = 0; route_pad(&pad, now + 6020000, NULL);
    expect_mouse(PS5_DESKTOP_MOUSE_BUTTON, PS5_DESKTOP_BUTTON_LEFT, 0, 0, 0, 0);
    pad.touches = 0; route_pad(&pad, now + 6030000, NULL);
    expect_no_input();

    /* A disconnect ends the touch without a click. */
    pad.touches = 2; pad.touch_id = 9; route_pad(&pad, now + 7000000, NULL);
    pad.connected = 0; route_pad(&pad, now + 7010000, NULL);
    pad.connected = 1; pad.touches = 0; route_pad(&pad, now + 7020000, NULL);
    expect_no_input();
    assert(voice_setting_reads == reads); /* The touchpad never starts Voice-to-Text. */
    voice_test_setting = NULL;
}

static struct pointer_event wheel_event;
static unsigned wheel_events;
static void record_wheel(const struct pointer_event *event, void *context)
{
    (void)context;
    assert(event->kind == POINTER_WHEEL);
    wheel_event = *event;
    wheel_events++;
}

static void test_mouse_scroll(void)
{
    struct input_event wheel = {.kind = INPUT_MOUSE_WHEEL, .dx = 2, .dy = -3};
    pointer_init(PS5_DESKTOP_WIDTH, PS5_DESKTOP_HEIGHT);
    pointer_input(&wheel, record_wheel, NULL);
    assert(wheel_event.dx == 240 && wheel_event.dy == 360); /* default is unchanged */
    for (int enabled = 0; enabled <= 1; enabled++)
    {
        pointer_set_invert_scroll(enabled);
        pointer_cancel(); /* input focus changes must preserve the preference */
        unsigned before = wheel_events;
        pointer_input(&wheel, record_wheel, NULL);
        assert(wheel_events == before + 1);
        assert(wheel_event.dx == (enabled ? -240 : 240));
        assert(wheel_event.dy == (enabled ? -360 : 360));
        wheel.dx = -wheel.dx; wheel.dy = -wheel.dy;
        pointer_input(&wheel, record_wheel, NULL);
        assert(wheel_event.dx == (enabled ? 240 : -240));
        assert(wheel_event.dy == (enabled ? 360 : -360));
        wheel.dx = -wheel.dx; wheel.dy = -wheel.dy;

        struct input_event pad = {.kind = INPUT_PAD, .connected = 1,
            .lx = 128, .ly = 128, .rx = 128, .ry = 128,
            .touches = 2, .touch_id = 1, .touch_x = 100, .touch_y = 100};
        pointer_input(&pad, record_wheel, NULL);
        pad.touch_x += 7; pad.touch_y -= 9;
        pointer_input(&pad, record_wheel, NULL);
        assert(wheel_event.dx == -14 && wheel_event.dy == -18);
        pointer_cancel();
        pad.touches = 0; pad.rx = 0; pad.ry = 0;
        pointer_input(&pad, record_wheel, NULL);
        pointer_frame(1000000, record_wheel, NULL);
        pointer_frame(1100000, record_wheel, NULL);
        assert(wheel_event.dx == -96 && wheel_event.dy == 96);
    }
    pointer_set_invert_scroll(0);
    pointer_cancel();
}

static void test_mouse_scroll_startup(void)
{
    static const struct { const char *text; int enabled; } cases[] = {
        {NULL, 1}, {"speed=2\n", 1}, {"invert_scroll=off\n", 0},
        {"speed=2\tinvert_scroll=on\nother=keep\n", 1},
        {"speed=2\tinvert_scroll=off\nother=keep\n", 0},
        {"invert_scroll=invalid\n", 1}, {"invert_scroll=OFF\n", 1},
        {"invert_scroll=on invert_scroll=off\n", 1},
        {"other_invert_scroll=off\n", 1}, {"invert_scroll=off-extra\n", 1},
    };
    struct input_event wheel = {.kind = INPUT_MOUSE_WHEEL, .dx = 1, .dy = 1};
    union ps5_title_input event;
    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); i++)
    {
        mouse_test_setting = cases[i].text;
        pointer_set_invert_scroll(!cases[i].enabled);
        unsigned reads_before = mouse_setting_reads;
        unsigned starts_before = input_start_calls;
        assert(pw_title_input_start() == EAGAIN);
        assert(mouse_setting_reads == reads_before + 1 && input_start_calls == starts_before + 1);
        mouse_test_setting = "invert_scroll=invalid\n"; /* no per-event reread */
        on_input(&wheel, NULL);
        assert(pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
        assert(event.header.type == PS5_DESKTOP_MOUSE);
        assert(event.mouse.kind == (PS5_DESKTOP_MOUSE_WHEEL | PS5_TITLE_MOUSE_RELATIVE));
        assert(event.mouse.wheel_x == (cases[i].enabled ? -120 : 120));
        assert(event.mouse.wheel_y == (cases[i].enabled ? 120 : -120));
        assert(mouse_setting_reads == reads_before + 1);
        assert(!pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
    }
    mouse_test_setting = NULL;
    pointer_set_invert_scroll(0);
    pointer_cancel();
}

int main(void)
{
    union ps5_title_input event;
    struct ps5_desktop_key key = {{PS5_DESKTOP_KEY, sizeof(key)}, 4, 1, 0};
    struct input_event device = {.kind = INPUT_MOUSE_MOVE, .dx = -100, .dy = 75};
    struct pointer_event pointer = {.kind = POINTER_MOVE};
    test_mouse_scroll();
    test_mouse_scroll_startup();
    {
        const unsigned chord = PAD_L3 | PAD_R3;
        assert(!osk_chord_update(PAD_L3 | PAD_CROSS, 1, 0));
        assert(!osk_chord_update(chord | PAD_CROSS, 1, 100));
        assert(!osk_chord_update(chord, 1, 2000000)); /* no one-second HUD action */
        /* A one-sample drop inside the hold is a flicker, not a release. */
        assert(!osk_chord_update(PAD_R3, 1, 2000001));
        assert(!osk_chord_update(chord, 1, 2000002));
        assert(!osk_chord_update(0, 1, 3000000));
        assert(!osk_chord_update(0, 1, 3039999));
        assert(osk_chord_update(0, 1, 3040000) == 1);
        /* Disconnect cancels rather than opening the keyboard. */
        assert(!osk_chord_update(chord, 1, 4000000));
        assert(!osk_chord_update(chord, 0, 5000000));
        assert(!osk_chord_update(0, 1, 5100000));
    }
    pointer_init(PS5_DESKTOP_WIDTH, PS5_DESKTOP_HEIGHT);
    test_keyboard_logging();
    {
        uint32_t image[CURSOR_SLOT_BYTES / sizeof(uint32_t)];
        cursor_build_image(image);
        for (unsigned y = 0; y < CURSOR_IMAGE_SIDE; y++)
            for (unsigned x = 0; x < CURSOR_IMAGE_SIDE; x++)
            {
                uint32_t expected = 0;
                if (y < PS5_CURSOR_HEIGHT && x < PS5_CURSOR_WIDTH)
                {
                    char pixel = ps5_cursor_arrow[y][x];
                    expected = pixel == '#' ? 0xff000000u :
                               pixel == '.' ? 0xffffffffu : 0;
                }
                assert(image[y * CURSOR_IMAGE_SIDE + x] == expected);
            }
    }
    assert(!pw_title_read_input(&event, sizeof(event), 1920, 1080, 3840, 2160));
    assert(cursor_x == 960 && cursor_y == 540);
    enqueue(&key);
    assert(!pw_title_read_input(&event, sizeof(event) - 1, 0, 0, 0, 0));
    assert(pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
    assert(event.key.usage == 4 && event.key.down == 1);
    for (unsigned i = 0; i <= INPUT_QUEUE_SIZE; i++) enqueue(&key);
    assert(count == 1);
    assert(pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
    assert(event.header.type == PS5_TITLE_INPUT_RESET);
    assert(pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
    assert(event.header.type == PS5_DESKTOP_KEY);
    assert(!pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
    enqueue(&key);
    pthread_mutex_lock(&input_lock);
    enqueue(&key); /* must return without waiting on our held mutex */
    pthread_mutex_unlock(&input_lock);
    assert(pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
    assert(event.header.type == PS5_TITLE_INPUT_RESET);
    assert(!pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
    on_input(&device, NULL);
    assert(pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
    assert(event.mouse.kind == (PS5_DESKTOP_MOUSE_MOVE | PS5_TITLE_MOUSE_RELATIVE));
    assert(event.mouse.x == -100 && event.mouse.y == 75);
    on_pointer(&pointer, NULL);
    assert(pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
    assert(event.mouse.kind == PS5_DESKTOP_MOUSE_MOVE);
    device = (struct input_event){.kind = INPUT_KEY, .code = 0x45, .down = 1};
    on_input(&device, NULL);
    assert(pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
    assert(event.key.usage == 0x45 && event.key.down);
    device.down = 0;
    on_input(&device, NULL);
    assert(pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
    assert(event.key.usage == 0x45 && !event.key.down);
    user = 1;
    device = (struct input_event){.kind = INPUT_PAD, .connected = 1, .code = PAD_L2,
        .lx = 128, .ly = 128, .rx = 128, .ry = 128, .l2 = 201};
    on_input(&device, NULL);
    assert(!osk_calls); /* L2 is a real trigger, never the GPU shortcut. */
    assert(!pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));

    {
        /* The shared desktop pointer (Battle.net): L3+R3 toggle the
         * keyboard once on release. L2 owns Escape; Options and R2 are
         * unmapped so the maintenance title can consume Options itself. */
        struct input_event pad = {.kind = INPUT_PAD, .connected = 1,
            .lx = 128, .ly = 128, .rx = 128, .ry = 128};
        static const unsigned sequence[] = {PAD_L2, PAD_L2 | PAD_R2, PAD_R2, 0,
            PAD_OPTIONS, 0, PAD_L3, PAD_L3 | PAD_R3, PAD_L3 | PAD_R3, PAD_R3, 0};
        text_events = escape_down = escape_up = 0;
        for (unsigned i = 0; i < sizeof(sequence) / sizeof(sequence[0]); i++)
        {
            pad.code = sequence[i];
            pointer_input(&pad, count_shortcuts, NULL);
            assert(text_events == (i >= 9));
        }
        pointer_options_escape(1);
        pad.code = PAD_OPTIONS;
        pointer_input(&pad, count_shortcuts, NULL);
        pad.code = 0;
        pointer_input(&pad, count_shortcuts, NULL);
        assert(escape_down == 2 && escape_up == 2);
        pointer_options_escape(0);
        pad.code = PAD_L3 | PAD_R3;
        pointer_input(&pad, count_text, NULL);
        pad = (struct input_event){.kind = INPUT_PAD, .lx = 128, .ly = 128, .rx = 128, .ry = 128};
        pointer_input(&pad, count_text, NULL);
        assert(text_events == 1);
        pad.connected = 1;
        pointer_input(&pad, count_text, NULL);
        assert(text_events == 1);
    }

    {
        struct ime_edit edit = {.erase = 1, .length = 2, .text = {'o', 'k'}, .enter = 1};
        route_ime(&edit);
        assert(pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
        assert(event.header.type == PS5_DESKTOP_KEY && event.key.usage == 0x2a && event.key.down);
        assert(pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
        assert(event.header.type == PS5_DESKTOP_KEY && event.key.usage == 0x2a && !event.key.down);
        assert(pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
        assert(event.header.type == PS5_DESKTOP_TEXT);
        {
            const struct ps5_desktop_text *text = (const void *)&event;
            assert(text->length == 2 && text->text[0] == 'o' && text->text[1] == 'k');
        }
        assert(pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
        assert(event.header.type == PS5_DESKTOP_KEY && event.key.usage == 0x28 && event.key.down);
        assert(pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
        assert(event.header.type == PS5_DESKTOP_KEY && event.key.usage == 0x28 && !event.key.down);
        assert(!pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));

        edit = (struct ime_edit){.length = 1, .text = {'x'}};
        route_ime(&edit);
        assert(pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
        assert(event.header.type == PS5_DESKTOP_TEXT);
        assert(!pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
    }

    {
        struct wine_ps5_gamepad_state state, same;
        unsigned packet;
        uint64_t lease, now = 2000000;
        assert(sizeof(state) == 16);
        assert(gamepad_axis(0, 0) == -32768 && gamepad_axis(255, 0) == 32767);
        assert(gamepad_axis(0, 1) == 32767 && gamepad_axis(255, 1) == -32767);
        for (unsigned v = 127; v <= 129; v++) assert(!gamepad_axis(v, 0));
        assert(gamepad_axis(126, 0) == -512 && gamepad_axis(130, 0) > 0);
        assert(!pw_title_get_gamepad(0, &state, 0));
        assert(state.pad.left_trigger == 201 && !atomic_load(&gamepad_poll_us));
        assert(pw_title_get_gamepad(1, &state, 1) == 1167);
        assert(pw_title_get_gamepad(4, &state, 1) == 160);
        assert(pw_title_get_gamepad(0, NULL, 1) == 160);
        assert(!atomic_load(&gamepad_poll_us));

        device.code = PAD_UP | PAD_DOWN | PAD_LEFT | PAD_RIGHT | PAD_OPTIONS | PAD_CREATE |
                      PAD_L3 | PAD_L1 | PAD_R1 | PAD_CROSS | PAD_CIRCLE | PAD_SQUARE | PAD_TRIANGLE;
        device.lx = 0; device.ly = 255; device.rx = 255; device.ry = 0;
        device.r2 = 255;
        /* Mapping itself has no OSK gating; isolated thumb clicks retain
         * their native XInput bits once the chord window expires. */
        gamepad_update(&device, device.code);
        assert(!pw_title_get_gamepad(0, &state, 0));
        assert(state.pad.buttons == 0xf37f);
        assert(state.pad.lx == -32768 && state.pad.ly == -32767);
        assert(state.pad.rx == 32767 && state.pad.ry == 32767);
        assert(state.pad.left_trigger == 201 && state.pad.right_trigger == 255);
        packet = state.packet;
        gamepad_update(&device, device.code);
        assert(!pw_title_get_gamepad(0, &same, 0) && same.packet == packet);
        gamepad_update(&device, PAD_R3);
        assert(!pw_title_get_gamepad(0, &state, 0) && state.pad.buttons == 0x80);
        assert(state.packet != packet);

        assert(!pw_title_set_gamepad_vibration(0, 65535, 32768));
        assert(motors[0] == 255 && motors[1] == 128);
        assert(pw_title_set_gamepad_vibration(1, 1, 1) == 1167);
        assert(pw_title_set_gamepad_vibration(4, 1, 1) == 160);
        assert(pw_title_set_gamepad_vibration(0, 65536, 1) == 160);
        vibration_result = -1;
        assert(pw_title_set_gamepad_vibration(0, 1, 1) == 50);
        vibration_result = 0;
        assert(!pw_title_set_gamepad_vibration(0, 65535, 32768));
        pw_title_enable_gamepad(0);
        assert(!motors[0] && !motors[1]);
        assert(!pw_title_get_gamepad(0, &state, 0) && !state.pad.buttons && !state.pad.lx);
        packet = vibration_calls;
        assert(!pw_title_set_gamepad_vibration(0, 256, 512));
        assert(vibration_calls == (int)packet);
        pw_title_enable_gamepad(1);
        assert(motors[0] == 1 && motors[1] == 2);

        /* Real pointer routing: fallback click, XInput takeover release,
         * touchpad click/motion preserved, then timeout restores fallback. */
        device = (struct input_event){.kind = INPUT_PAD, .connected = 1, .code = PAD_CROSS,
            .lx = 128, .ly = 128, .rx = 128, .ry = 128};
        pointer_init(PS5_DESKTOP_WIDTH, PS5_DESKTOP_HEIGHT);
        route_pad(&device, now, NULL);
        assert(pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
        assert(event.mouse.button == PS5_DESKTOP_BUTTON_LEFT && event.mouse.down);
        atomic_store(&gamepad_poll_us, now);
        route_pad(&device, now + 1, NULL);
        assert(pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
        assert(event.mouse.button == PS5_DESKTOP_BUTTON_LEFT && !event.mouse.down);
        assert(!pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
        assert(!pw_title_get_gamepad(0, &state, 0) && state.pad.buttons == 0x1000);
        device.code |= PAD_TOUCHPAD;
        device.touches = 1; device.touch_id = 1; device.touch_x = 200; device.touch_y = 200;
        route_pad(&device, now + 2, NULL);
        assert(pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0) && event.mouse.down);
        device.touch_x += 20;
        route_pad(&device, now + 3, NULL);
        assert(pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
        assert(event.mouse.kind == (PS5_DESKTOP_MOUSE_MOVE | PS5_TITLE_MOUSE_RELATIVE));
        assert(event.mouse.x == 40 && !event.mouse.y);
        device.touches = 0;
        route_pad(&device, now + 4, NULL);
        assert(!pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
        device.touches = 1; device.touch_x = 1500; device.touch_y = 600;
        route_pad(&device, now + 5, NULL); /* Lift/re-touch rebases even with the same id. */
        assert(!pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
        device.touch_id = 2; device.touch_x = 100; device.touch_y = 100;
        route_pad(&device, now + 6, NULL); /* Replacement finger also rebases. */
        assert(!pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
        device.touch_x -= 7; device.touch_y += 3;
        route_pad(&device, now + 7, NULL);
        assert(pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
        assert(event.mouse.kind == (PS5_DESKTOP_MOUSE_MOVE | PS5_TITLE_MOUSE_RELATIVE));
        assert(event.mouse.x == -14 && event.mouse.y == 6);
        route_pad(&device, now + 8, NULL); /* Replaying the cached sample must not move. */
        assert(!pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
        device.code = PAD_CROSS; device.touches = 0;
        route_pad(&device, now + 9, NULL);
        assert(pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0) && !event.mouse.down);
        assert(event.mouse.kind == (PS5_DESKTOP_MOUSE_BUTTON | PS5_TITLE_MOUSE_RELATIVE));
        /* Pressed, two fingers still move the raw mouse, and a press is always
         * left: WoW's movie can use this one escape hatch during an XInput lease. */
        device.touches = 2; device.code |= PAD_TOUCHPAD;
        route_pad(&device, now + 10, NULL);
        assert(pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
        assert(event.mouse.kind == (PS5_DESKTOP_MOUSE_BUTTON | PS5_TITLE_MOUSE_RELATIVE));
        assert(event.mouse.button == PS5_DESKTOP_BUTTON_LEFT && event.mouse.down);
        device.touch_x += 10; device.touch_y -= 5;
        route_pad(&device, now + 11, NULL);
        assert(pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
        assert(event.mouse.kind == (PS5_DESKTOP_MOUSE_MOVE | PS5_TITLE_MOUSE_RELATIVE));
        assert(event.mouse.x == 20 && event.mouse.y == -10);
        device.touches = 0; device.code = PAD_CROSS;
        route_pad(&device, now + 12, NULL);
        assert(pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0) && !event.mouse.down);
        route_pad(&device, now + 1000000, NULL);
        assert(pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0) && event.mouse.down);
        device.touches = 1; device.touch_id = 3; device.touch_x = 500; device.touch_y = 500;
        route_pad(&device, now + 1000001, NULL);
        assert(!pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
        device.touch_x += 2; device.touch_y += 4;
        route_pad(&device, now + 1000002, NULL);
        assert(pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0));
        assert(event.mouse.kind == (PS5_DESKTOP_MOUSE_MOVE | PS5_TITLE_MOUSE_RELATIVE));
        assert(event.mouse.x == 4 && event.mouse.y == 8); /* Also relative outside XInput mode. */
        device.touches = 0;
        pw_title_get_gamepad(0, &state, 1);
        lease = atomic_load(&gamepad_poll_us);
        assert(lease && gamepad_mode(lease) && !gamepad_mode(lease + 1000000));
        pw_title_enable_gamepad(0);
        assert(!gamepad_mode(lease));
        pw_title_enable_gamepad(1);
        device.code = 0;
        route_pad(&device, lease, NULL);
        assert(pw_title_read_input(&event, sizeof(event), 0, 0, 0, 0) && !event.mouse.down);

        /* Short chord opens OSK only on release; both thumb buttons remain
         * swallowed, other buttons/triggers are unchanged before OSK opens. */
        now = lease + 2000000;
        device.code = PAD_L3;
        route_pad(&device, now, NULL);
        assert(!pw_title_get_gamepad(0, &state, 0) && !state.pad.buttons);
        device.code |= PAD_R3 | PAD_CROSS;
        device.l2 = 255; device.lx = 0;
        route_pad(&device, now + 4000, NULL);
        assert(!osk_calls && !osk_open);
        assert(!pw_title_get_gamepad(0, &state, 0));
        assert(state.pad.buttons == 0x1000 && state.pad.left_trigger == 255);
        device.code = PAD_R3;
        route_pad(&device, now + 8000, NULL);
        assert(!osk_calls && !osk_open);
        route_pad(&device, now + 48000, NULL);
        assert(osk_calls == 1 && osk_open);
        assert(!strcmp(logged_line, "title pad chord action=osk"));
        assert(!pw_title_get_gamepad(0, &state, 0));
        assert(!state.pad.buttons && !state.pad.left_trigger && !state.pad.lx);
        osk_open = 0;
        device.code = 0;
        route_pad(&device, now + 52000, NULL);
        device.code = PAD_L3;
        route_pad(&device, now + 60000, NULL);
        route_pad(&device, now + 140000, NULL);
        assert(!pw_title_get_gamepad(0, &state, 0) && state.pad.buttons == 0x40);
        device.code = 0;
        route_pad(&device, now + 144000, NULL);
        device.code = PAD_R3;
        route_pad(&device, now + 148000, NULL);
        device.code = 0;
        route_pad(&device, now + 152000, NULL);
        assert(!pw_title_get_gamepad(0, &state, 0) && state.pad.buttons == 0x80);
        route_pad(&device, now + 232000, NULL);
        assert(!pw_title_get_gamepad(0, &state, 0) && !state.pad.buttons);
        device.connected = 0;
        route_pad(&device, now + 236000, NULL);
        assert(pw_title_get_gamepad(0, &state, 0) == 1167);
        assert(pw_title_set_gamepad_vibration(0, 0, 0) == 1167);

        /* Hardware cursor: shown on motion, hidden after 3 s idle, shown
         * again on motion; gamepad use alone does not hide it. */
        {
            static uint32_t image[2 * CURSOR_SLOT_BYTES / sizeof(uint32_t)];
            uint64_t t = now + 300000000ull;
            cursor_image = image;
            cursor_open = 1;
            pointer_set_position(100, 100);
            cursor_update(t);
            assert(cursor_shown);
            cursor_update(t + 2999999);
            assert(cursor_shown);
            cursor_update(t + 3000000);
            assert(!cursor_shown);
            pointer_set_position(101, 100);
            cursor_update(t + 3000001);
            assert(cursor_shown);
            atomic_store(&gamepad_poll_us, t + 3000002);
            cursor_update(t + 3000003);
            assert(cursor_shown);
            cursor_update(t + 6000001);
            assert(!cursor_shown);
            cursor_image = NULL;
        }
    }
    test_cursor_shapes();
    test_voice_routing();
    test_touchpad_gestures();
    puts("runtime GPU input queue/routing/XInput/IME: PASS");
    return 0;
}
