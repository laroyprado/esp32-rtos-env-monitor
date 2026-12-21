#include "minitest.h"
#include "validate.h"

static env_sample_t mk(int32_t t, uint32_t h, uint32_t p) { env_sample_t s = {t, h, p}; return s; }

static validator_t make(void) {
    validator_t v; valid_limits_t l = valid_default_limits();
    validator_init(&v, &l);
    return v;
}

static void test_normal_sample(void) {
    validator_t v = make(); env_sample_t s = mk(2400, 5000, 101300);
    CHECK_EQ(validator_check(&v, &s), VALID_OK);
}

static void test_out_of_range(void) {
    validator_t v = make();
    env_sample_t hot = mk(9000, 5000, 101300), wet = mk(2400, 10500, 101300), low = mk(2400, 5000, 20000);
    CHECK_EQ(validator_check(&v, &hot), VALID_OUT_OF_RANGE);
    CHECK_EQ(validator_check(&v, &wet), VALID_OUT_OF_RANGE);
    CHECK_EQ(validator_check(&v, &low), VALID_OUT_OF_RANGE);
}

static void test_jump_is_detected(void) {
    validator_t v = make();
    env_sample_t a = mk(2400, 5000, 101300), b = mk(3600, 5000, 101300);
    CHECK_EQ(validator_check(&v, &a), VALID_OK);
    CHECK_EQ(validator_check(&v, &b), VALID_JUMP);   /* +12 C in one sample */
}

static void test_rejected_sample_keeps_the_reference(void) {
    validator_t v = make();
    env_sample_t a = mk(2400, 5000, 101300), bad = mk(3600, 5000, 101300), c = mk(2500, 5000, 101300);
    validator_check(&v, &a);
    validator_check(&v, &bad);
    CHECK_EQ(validator_check(&v, &c), VALID_OK);     /* still compared with a, not with bad */
}

static void test_first_sample_has_no_jump_check(void) {
    validator_t v = make(); env_sample_t s = mk(-3000, 1000, 95000);
    CHECK_EQ(validator_check(&v, &s), VALID_OK);
}

int main(void) {
    RUN(test_normal_sample);
    RUN(test_out_of_range);
    RUN(test_jump_is_detected);
    RUN(test_rejected_sample_keeps_the_reference);
    RUN(test_first_sample_has_no_jump_check);
    return TEST_REPORT();
}
