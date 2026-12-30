#ifndef _FW_OPEN_TEST_SUPPORT_H_
#define _FW_OPEN_TEST_SUPPORT_H_

#include <fcntl.h>
#include <linux/fs.h>

static bool test_scope_active;
static bool test_scope_at_open;
static const char *test_path;
static int test_flags;
static umode_t test_mode;
static struct file test_file;
static struct file *test_next_return = &test_file;

static void test_scope_enter(void)
{
	test_scope_active = true;
}

static void test_reset(void)
{
	test_scope_active = false;
	test_scope_at_open = false;
	test_path = nullptr;
	test_flags = 0;
	test_mode = 0;
	test_next_return = &test_file;
}

extern "C" struct file *filp_open(const char *path, int flags, umode_t mode)
{
	test_scope_at_open = test_scope_active;
	test_path = path;
	test_flags = flags;
	test_mode = mode;
	return test_next_return;
}

#endif
