#include <string.h>

#include "airmidi/settings.h"
#include "unity.h"

void setUp(void) {}
void tearDown(void) {}

static const uint8_t mac[6] = {0x10, 0xBD, 0xA3, 0x8F, 0x75, 0x30};

static void test_defaults_are_valid(void) {
    settings_t s;
    settings_defaults(&s, mac);
    TEST_ASSERT_EQUAL_STRING("airmidi-7530", s.name);
    TEST_ASSERT_TRUE(s.ble);
    TEST_ASSERT_FALSE(s.network);
    TEST_ASSERT_FALSE(s.espnow);
    TEST_ASSERT_FALSE(s.setup);
    TEST_ASSERT_EQUAL(500, s.sysex_timeout_ms);
    TEST_ASSERT_EQUAL_STRING("", s.ble_device);  // connects to nothing until told
    TEST_ASSERT_EQUAL_STRING("airmidi", s.espnow_group);
    TEST_ASSERT_EQUAL(TRS_TYPE_A, s.trs_out);
    TEST_ASSERT_NULL(settings_check(&s));
}

static void test_name_rules(void) {
    settings_t s;
    settings_defaults(&s, mac);
    strcpy(s.name, "");
    TEST_ASSERT_NOT_NULL(settings_check(&s));
    strcpy(s.name, "stage left");
    TEST_ASSERT_NOT_NULL(settings_check(&s));
    strcpy(s.name, "-box");
    TEST_ASSERT_NOT_NULL(settings_check(&s));
    strcpy(s.name, "box-");
    TEST_ASSERT_NOT_NULL(settings_check(&s));
    strcpy(s.name, "Stage-Left-2");
    TEST_ASSERT_NULL(settings_check(&s));
    memset(s.name, 'a', sizeof s.name);  // not terminated: must not read past the array
    TEST_ASSERT_NOT_NULL(settings_check(&s));
    memset(s.name, 'a', SETTINGS_NAME_MAX);
    s.name[SETTINGS_NAME_MAX] = 0;
    TEST_ASSERT_NULL(settings_check(&s));
}

static void test_timeout_range(void) {
    settings_t s;
    settings_defaults(&s, mac);
    s.sysex_timeout_ms = SETTINGS_SYSEX_TIMEOUT_MIN - 1;
    TEST_ASSERT_NOT_NULL(settings_check(&s));
    s.sysex_timeout_ms = SETTINGS_SYSEX_TIMEOUT_MAX + 1;
    TEST_ASSERT_NOT_NULL(settings_check(&s));
    s.sysex_timeout_ms = SETTINGS_SYSEX_TIMEOUT_MAX;
    TEST_ASSERT_NULL(settings_check(&s));
}

// The three switches add up to the mode net.c runs in; Setup wins over Network, and forces BLE on for pairing.
static void test_switches_make_a_mode(void) {
    settings_t s;
    settings_defaults(&s, mac);
    TEST_ASSERT_EQUAL(AIRMIDI_MODE_PLAY, settings_mode(&s));
    TEST_ASSERT_TRUE(settings_ble_on(&s));
    s.ble = false;  // a wired-only box
    TEST_ASSERT_FALSE(settings_ble_on(&s));
    s.network = true;
    TEST_ASSERT_EQUAL(AIRMIDI_MODE_NETWORK, settings_mode(&s));
    s.ble = true;
    TEST_ASSERT_TRUE(settings_ble_on(&s));
    s.setup = true;
    TEST_ASSERT_EQUAL(AIRMIDI_MODE_SETUP, settings_mode(&s));
    TEST_ASSERT_TRUE(settings_ble_on(&s));
}

static void test_restart_rules(void) {
    settings_t a, b, c;
    settings_defaults(&a, mac);
    b = a;
    TEST_ASSERT_FALSE(settings_needs_restart(&a, &b));
    b.network = true;  // joins and leaves Wi-Fi live
    TEST_ASSERT_FALSE(settings_needs_restart(&a, &b));
    b.setup = true;
    TEST_ASSERT_FALSE(settings_needs_restart(&a, &b));  // BLE is already on in both
    b.ble = false;                                      // forced on by setup: no effect on the stack
    TEST_ASSERT_FALSE(settings_needs_restart(&a, &b));
    b.setup = false;  // BLE has to go off: restart
    TEST_ASSERT_TRUE(settings_needs_restart(&a, &b));
    b = a;
    b.espnow = true;
    TEST_ASSERT_TRUE(settings_needs_restart(&a, &b));
    c = b;
    c.setup = true;  // Setup runs no ESP-NOW: entering it has to stop the task
    TEST_ASSERT_TRUE(settings_needs_restart(&b, &c));
    TEST_ASSERT_TRUE(settings_needs_restart(&c, &b));  // and leaving it has to start the task again
    TEST_ASSERT_FALSE(settings_needs_restart(&b, &b));
    b = a;
    b.ble = false;
    b.network = true;
    TEST_ASSERT_TRUE(settings_needs_restart(&a, &b));  // Bluetooth goes off
    b = a;
    strcpy(b.name, "other");
    TEST_ASSERT_TRUE(settings_needs_restart(&a, &b));
    b = a;
    b.sysex_timeout_ms = 750;
    TEST_ASSERT_TRUE(settings_needs_restart(&a, &b));
    b = a;
    strcpy(b.espnow_group, "other");
    TEST_ASSERT_TRUE(settings_needs_restart(&a, &b));
}

// The BLE device to connect to: empty (none), "*" (any), or a name as advertised, which may have spaces.
static void test_ble_device_rules(void) {
    settings_t s;
    settings_defaults(&s, mac);
    strcpy(s.ble_device, "*");
    TEST_ASSERT_NULL(settings_check(&s));
    strcpy(s.ble_device, "microKEY Air-37");
    TEST_ASSERT_NULL(settings_check(&s));
    strcpy(s.ble_device, "tab\there");
    TEST_ASSERT_NOT_NULL(settings_check(&s));
    s.ble_device[0] = (char)0xC3;  // UTF-8 is not accepted: the name is compared byte for byte with the advertisement
    TEST_ASSERT_NOT_NULL(settings_check(&s));
    memset(s.ble_device, 'a', sizeof s.ble_device);  // not terminated
    TEST_ASSERT_NOT_NULL(settings_check(&s));
}

static void test_espnow_group_rules(void) {
    settings_t s;
    settings_defaults(&s, mac);
    strcpy(s.espnow_group, "");
    TEST_ASSERT_NOT_NULL(settings_check(&s));
    strcpy(s.espnow_group, "stage left");
    TEST_ASSERT_NOT_NULL(settings_check(&s));
    strcpy(s.espnow_group, "Stage-2");
    TEST_ASSERT_NULL(settings_check(&s));
    memset(s.espnow_group, 'a', sizeof s.espnow_group);  // not terminated
    TEST_ASSERT_NOT_NULL(settings_check(&s));
}

static void test_mode_names(void) {
    TEST_ASSERT_EQUAL_STRING("play", airmidi_mode_name(AIRMIDI_MODE_PLAY));
    TEST_ASSERT_EQUAL_STRING("network", airmidi_mode_name(AIRMIDI_MODE_NETWORK));
    TEST_ASSERT_EQUAL_STRING("setup", airmidi_mode_name(AIRMIDI_MODE_SETUP));
    TEST_ASSERT_EQUAL_STRING("?", airmidi_mode_name(AIRMIDI_MODE_COUNT));
}

static void test_trs_type(void) {
    settings_t s;
    settings_defaults(&s, mac);
    s.trs_out = TRS_TYPE_B;
    TEST_ASSERT_NULL(settings_check(&s));
    s.trs_out = TRS_TYPE_AUTO;  // valid in the shared rules; the firmware accepts only A and B from the API
    TEST_ASSERT_NULL(settings_check(&s));
    s.trs_out = TRS_TYPE_COUNT;
    TEST_ASSERT_NOT_NULL(settings_check(&s));
    TEST_ASSERT_EQUAL_STRING("auto", trs_type_name(TRS_TYPE_AUTO));
    TEST_ASSERT_EQUAL_STRING("A", trs_type_name(TRS_TYPE_A));
    TEST_ASSERT_EQUAL_STRING("B", trs_type_name(TRS_TYPE_B));
    TEST_ASSERT_EQUAL_STRING("?", trs_type_name(TRS_TYPE_COUNT));
    TEST_ASSERT_EQUAL(TRS_TYPE_AUTO, trs_type_from_name("auto"));
    TEST_ASSERT_EQUAL(TRS_TYPE_A, trs_type_from_name("a"));
    TEST_ASSERT_EQUAL(TRS_TYPE_B, trs_type_from_name("B"));
    TEST_ASSERT_EQUAL(TRS_TYPE_COUNT, trs_type_from_name("C"));
    TEST_ASSERT_EQUAL(TRS_TYPE_COUNT, trs_type_from_name(NULL));
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_defaults_are_valid);
    RUN_TEST(test_name_rules);
    RUN_TEST(test_timeout_range);
    RUN_TEST(test_switches_make_a_mode);
    RUN_TEST(test_restart_rules);
    RUN_TEST(test_ble_device_rules);
    RUN_TEST(test_espnow_group_rules);
    RUN_TEST(test_mode_names);
    RUN_TEST(test_trs_type);
    return UNITY_END();
}
