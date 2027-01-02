// Numbers of faces in settings and storage, and messages that name a place in a layout file.
#include "device.h"
#include "face.h"
#include "layout.h"
#include "sedum/ui.h"

void setUp(void) { dev_start(utc_ms(2027, 1, 1, 13, 35, 0)); }
void tearDown(void) { faces_use(NULL); }

static void test_list_begins_with_0_and_goes_up(void)
{
    TEST_ASSERT_EQUAL(0, sed_faces[0].number);
    for (int i = 1; i < sed_face_count; i++) TEST_ASSERT_GREATER_THAN(sed_faces[i - 1].number, sed_faces[i].number);
    TEST_ASSERT_EQUAL(sed_face_count, faces_built.count);
    for (int i = 0; i < sed_face_count; i++) TEST_ASSERT_EQUAL(sed_faces[i].number, faces_built.face[i].number);
}

static void test_settings_go_through_every_face(void)
{
    for (int i = 1; i <= sed_face_count; i++) {
        dev_start(utc_ms(2027, 1, 1, 13, 35, 0));
        dev_hold(SET, 3000);
        dev_open_field("Clock face");
        dev_press_n(PLUS, i);
        dev_press(SET);
        TEST_ASSERT_EQUAL(sed_faces[i % sed_face_count].number, dev.s.clock.face);
    }
}

static void test_choice_survives_a_face_that_is_gone(void)
{
    dev.s.clock.face = 200;
    sed_view v;
    dev_view(&v);
    TEST_ASSERT_EQUAL(0, v.face);
    uint8_t buf[SED_RECORD_MAX];
    sed_state back;
    sed_init(&back);
    size_t n = sed_record_write(&dev.s, SED_REC_CLOCK, buf);
    TEST_ASSERT_TRUE(sed_record_read(&back, SED_REC_CLOCK, buf, n));
    TEST_ASSERT_EQUAL(200, back.clock.face); // there again with a firmware that has the face
}

static void draw(const face_element *element, int elements)
{
    const face only = {0, element, (int16_t)elements};
    const face_list list = {&only, 1};
    faces_use(&list);
    sed_view v;
    dev_view(&v);
    sed_ui_draw(&v, NULL);
    faces_use(NULL);
}

static face_element text(const char *source, const char *t, int x, int y)
{
    return (face_element){.source = source, .kind = FACE_TEXT, .text = t, .fonts = 1, .x = (int16_t)x, .y = (int16_t)y};
}

static void test_message_names_file_and_line(void)
{
    sed_ui_faults();
    draw((face_element[]){text("mine.toml:7", "{date}", 150, 50)}, 1);
    TEST_ASSERT_GREATER_THAN(0, sed_ui_faults());
    TEST_ASSERT_EQUAL_STRING_LEN("mine.toml:7: ", sed_ui_fault_text(), 13);
    draw((face_element[]){text("a.toml:1", "{time}", 50, 50), text("b.toml:2", "{time}", 60, 55)}, 2);
    TEST_ASSERT_GREATER_THAN(0, sed_ui_faults());
    TEST_ASSERT_EQUAL_STRING_LEN("b.toml:2: ", sed_ui_fault_text(), 10);
}

static void test_empty_value_takes_its_space_along(void)
{
    sed_ui_faults();
    // Ends just at the edge only without the spaces of am/pm and summer time.
    draw((face_element[]){text("mine.toml:1", "{time} {am pm} {dst}", 164, 50)}, 1);
    TEST_ASSERT_EQUAL_MESSAGE(0, sed_ui_faults(), sed_ui_fault_text());
}

int main(void)
{
    sed_ui_init(&layout);
    UNITY_BEGIN();
    RUN_TEST(test_list_begins_with_0_and_goes_up);
    RUN_TEST(test_settings_go_through_every_face);
    RUN_TEST(test_choice_survives_a_face_that_is_gone);
    RUN_TEST(test_message_names_file_and_line);
    RUN_TEST(test_empty_value_takes_its_space_along);
    return UNITY_END();
}
