#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>
#include "core/format.h"

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)

static void check_str(const char* got, const char* want)
{
	if (strcmp(got, want) != 0)
	{
		printf("FAIL str: got [%s] want [%s]\n", got, want);
		failures++;
	}
}

static void test_dtos(void)
{
	char buf[32];
	s8_t i8 = -128;
	s16_t i16 = -32768;
	s32_t i32 = (s32_t)0x80000000;
	s64_t i64 = (s64_t)0x8000000000000000ULL;
	s32_t zero = 0;
	s32_t one = 1;
	CHECK(format_dtos(buf, sizeof(buf), &i8, 1));
	check_str(buf, "-128");
	CHECK(format_dtos(buf, sizeof(buf), &i16, 2));
	check_str(buf, "-32768");
	CHECK(format_dtos(buf, sizeof(buf), &i32, 4));
	check_str(buf, "-2147483648");
	CHECK(format_dtos(buf, sizeof(buf), &i64, 8));
	check_str(buf, "-9223372036854775808");
	CHECK(format_dtos(buf, sizeof(buf), &zero, 4));
	check_str(buf, "0");
	CHECK(format_dtos(buf, sizeof(buf), &one, 4));
	check_str(buf, "1");
	CHECK(!format_dtos(buf, 2, &i32, 4));
	CHECK(!format_dtos(buf, sizeof(buf), &i32, 3));
	CHECK(!format_dtos(0, sizeof(buf), &i32, 4));
	CHECK(!format_dtos(buf, sizeof(buf), 0, 4));
}

static void test_utos(void)
{
	char buf[32];
	u8_t u8 = 255;
	u16_t u16 = 65535;
	u32_t u32 = 0xFFFFFFFFu;
	u64_t u64 = 0xFFFFFFFFFFFFFFFFULL;
	u32_t zero = 0;
	CHECK(format_utos(buf, sizeof(buf), &u8, 1));
	check_str(buf, "255");
	CHECK(format_utos(buf, sizeof(buf), &u16, 2));
	check_str(buf, "65535");
	CHECK(format_utos(buf, sizeof(buf), &u32, 4));
	check_str(buf, "4294967295");
	CHECK(format_utos(buf, sizeof(buf), &u64, 8));
	check_str(buf, "18446744073709551615");
	CHECK(format_utos(buf, sizeof(buf), &zero, 4));
	check_str(buf, "0");
	CHECK(!format_utos(buf, 2, &u32, 4));
}

static void test_mtos(void)
{
	char buf[16];
	unsigned char bytes[4] = { 0xDE, 0xAD, 0xBE, 0xEF };
	unsigned char one = 0x0A;
	CHECK(format_mtos(buf, sizeof(buf), bytes, 4));
	check_str(buf, "deadbeef");
	CHECK(format_mtos(buf, sizeof(buf), &one, 1));
	check_str(buf, "0a");
	CHECK(!format_mtos(buf, 8, bytes, 4));
	CHECK(!format_mtos(buf, sizeof(buf), bytes, 0));
}

static void test_ftos(void)
{
	char buf[64];
	f32_t f;
	f64_t d;
	f = 0.0f;
	CHECK(format_ftos(buf, sizeof(buf), &f, 4));
	check_str(buf, "0");
	f = -0.0f;
	CHECK(format_ftos(buf, sizeof(buf), &f, 4));
	check_str(buf, "-0");
	f = 0.1f;
	CHECK(format_ftos(buf, sizeof(buf), &f, 4));
	check_str(buf, "0.1");
	CHECK((float)strtod(buf, 0) == f);
	f = 1.5f;
	CHECK(format_ftos(buf, sizeof(buf), &f, 4));
	check_str(buf, "1.5");
	f = FLT_MAX;
	CHECK(format_ftos(buf, sizeof(buf), &f, 4));
	CHECK((float)strtod(buf, 0) == f);
	f = FLT_MIN;
	CHECK(format_ftos(buf, sizeof(buf), &f, 4));
	CHECK((float)strtod(buf, 0) == f);

	d = 0.1;
	CHECK(format_ftos(buf, sizeof(buf), &d, 8));
	check_str(buf, "0.1");
	CHECK(strtod(buf, 0) == d);
	d = 1e20;
	CHECK(format_ftos(buf, sizeof(buf), &d, 8));
	CHECK(strtod(buf, 0) == d);
	d = 1e-20;
	CHECK(format_ftos(buf, sizeof(buf), &d, 8));
	CHECK(strtod(buf, 0) == d);
	d = DBL_MAX;
	CHECK(format_ftos(buf, sizeof(buf), &d, 8));
	CHECK(strtod(buf, 0) == d);
	d = DBL_MIN;
	CHECK(format_ftos(buf, sizeof(buf), &d, 8));
	CHECK(strtod(buf, 0) == d);

	d = NAN;
	CHECK(format_ftos(buf, sizeof(buf), &d, 8));
	check_str(buf, "nan");
	d = INFINITY;
	CHECK(format_ftos(buf, sizeof(buf), &d, 8));
	check_str(buf, "inf");
	d = -INFINITY;
	CHECK(format_ftos(buf, sizeof(buf), &d, 8));
	check_str(buf, "-inf");

	f = 1.0f;
	CHECK(!format_ftos(buf, 1, &f, 4));
	CHECK(!format_ftos(buf, sizeof(buf), &f, 2));
	CHECK(!format_ftos(0, sizeof(buf), &f, 4));
}

static void test_stod(void)
{
	s8_t i8 = 0;
	s16_t i16 = 0;
	s32_t i32 = 0;
	s64_t i64 = 0;
	CHECK(format_stod(&i8, 1, "-128", 4));
	CHECK(i8 == -128);
	CHECK(format_stod(&i8, 1, "127", 3));
	CHECK(i8 == 127);
	CHECK(format_stod(&i16, 2, "-32768", 6));
	CHECK(i16 == -32768);
	CHECK(format_stod(&i16, 2, "32767", 5));
	CHECK(i16 == 32767);
	CHECK(format_stod(&i32, 4, "-2147483648", 11));
	CHECK(i32 == (s32_t)(-2147483647 - 1));
	CHECK(format_stod(&i32, 4, "2147483647", 10));
	CHECK(i32 == 2147483647);
	CHECK(format_stod(&i64, 8, "-9223372036854775808", 20));
	CHECK(i64 == (s64_t)(-9223372036854775807LL - 1));
	CHECK(format_stod(&i64, 8, "9223372036854775807", 19));
	CHECK(i64 == 9223372036854775807LL);
	CHECK(format_stod(&i32, 4, "+42", 3));
	CHECK(i32 == 42);
	CHECK(format_stod(&i32, 4, "42", 2));
	CHECK(i32 == 42);
	{
		const char* s = "42\0junk";
		CHECK(format_stod(&i32, 4, s, 7));
		CHECK(i32 == 42);
	}
	CHECK(!format_stod(&i8, 1, "128", 3));
	CHECK(!format_stod(&i8, 1, "-129", 4));
	CHECK(!format_stod(&i8, 1, "", 0));
	CHECK(!format_stod(&i8, 1, "-", 1));
	CHECK(!format_stod(&i8, 1, "+", 1));
	CHECK(!format_stod(&i8, 1, "1x", 2));
	CHECK(!format_stod(&i8, 1, " 1", 2));
	CHECK(!format_stod(&i8, 1, "1 ", 2));
	CHECK(!format_stod(&i8, 1, "--1", 3));
	CHECK(!format_stod(0, 1, "1", 1));
	CHECK(!format_stod(&i8, 3, "1", 1));
}

static void test_stou(void)
{
	u8_t u8 = 0;
	u16_t u16 = 0;
	u32_t u32 = 0;
	u64_t u64 = 0;
	CHECK(format_stou(&u8, 1, "255", 3));
	CHECK(u8 == 255);
	CHECK(format_stou(&u16, 2, "65535", 5));
	CHECK(u16 == 65535);
	CHECK(format_stou(&u32, 4, "4294967295", 10));
	CHECK(u32 == 0xFFFFFFFFu);
	CHECK(format_stou(&u64, 8, "18446744073709551615", 20));
	CHECK(u64 == 0xFFFFFFFFFFFFFFFFULL);
	CHECK(format_stou(&u32, 4, "+42", 3));
	CHECK(u32 == 42);
	CHECK(!format_stou(&u8, 1, "256", 3));
	CHECK(!format_stou(&u8, 1, "-1", 2));
	CHECK(!format_stou(&u8, 1, "1x", 2));
	CHECK(!format_stou(&u64, 8, "18446744073709551616", 20));
	CHECK(!format_stou(0, 1, "1", 1));
}

static void test_stof(void)
{
	f32_t f = 0;
	f64_t d = 0;
	CHECK(format_stof(&f, 4, "0.1", 3));
	CHECK(f == 0.1f);
	CHECK(format_stof(&f, 4, "1.5", 3));
	CHECK(f == 1.5f);
	CHECK(format_stof(&f, 4, "-1.5", 4));
	CHECK(f == -1.5f);
	CHECK(format_stof(&f, 4, "1e2", 3));
	CHECK(f == 100.0f);
	CHECK(format_stof(&f, 4, "1E-2", 4));
	CHECK(f == 0.01f);
	CHECK(format_stof(&f, 4, "nan", 3));
	CHECK(f != f);
	CHECK(format_stof(&f, 4, "inf", 3));
	CHECK(isinf(f) && f > 0);
	CHECK(format_stof(&f, 4, "-inf", 4));
	CHECK(isinf(f) && f < 0);
	CHECK(format_stof(&d, 8, "0.1", 3));
	CHECK(d == 0.1);
	CHECK(format_stof(&d, 8, "1e-20", 5));
	CHECK(d == 1e-20);
	CHECK(!format_stof(&f, 4, "", 0));
	CHECK(!format_stof(&f, 4, "1.2.3", 5));
	CHECK(!format_stof(&f, 4, "1e", 2));
	CHECK(!format_stof(&f, 4, "1e+", 3));
	CHECK(!format_stof(&f, 4, "abc", 3));
	CHECK(!format_stof(&f, 4, "1,5", 3));
	CHECK(!format_stof(&f, 4, "0x1p3", 5));
	CHECK(!format_stof(&f, 4, " 1", 2));
	CHECK(!format_stof(&f, 4, "1 ", 2));
	CHECK(!format_stof(&f, 2, "1", 1));
}

static void test_stom(void)
{
	u8_t bytes[4];
	bytes[0] = 0;
	bytes[1] = 0;
	bytes[2] = 0;
	bytes[3] = 0;
	CHECK(format_stom(bytes, 4, "deadbeef", 8));
	CHECK(bytes[0] == 0xDE && bytes[1] == 0xAD && bytes[2] == 0xBE && bytes[3] == 0xEF);
	CHECK(format_stom(bytes, 4, "DEADBEEF", 8));
	CHECK(bytes[0] == 0xDE && bytes[1] == 0xAD && bytes[2] == 0xBE && bytes[3] == 0xEF);
	CHECK(format_stom(bytes, 4, "0a0b0c0d", 8));
	CHECK(bytes[0] == 0x0A && bytes[1] == 0x0B && bytes[2] == 0x0C && bytes[3] == 0x0D);
	{
		const char* s = "deadbeef\0";
		CHECK(format_stom(bytes, 4, s, 9));
		CHECK(bytes[0] == 0xDE && bytes[3] == 0xEF);
	}
	CHECK(!format_stom(bytes, 4, "deadbee", 7));
	CHECK(!format_stom(bytes, 4, "deadbeef00", 10));
	CHECK(!format_stom(bytes, 4, "deadbeeg", 8));
	CHECK(!format_stom(bytes, 0, "", 0));
	CHECK(!format_stom(0, 4, "deadbeef", 8));
}

static void test_printf(void)
{
	char buf[128];
	object_t args[8];
	qty_t n = 0;
	args[0].s32 = -42;
	args[1].u32 = 42;
	args[2].s64 = -1234567890123LL;
	args[3].u64 = 0xFFFFFFFFFFFFFFFFULL;
	args[4].f32 = 1.5f;
	args[5].f64 = 0.1;
	args[6].s8 = 'Z';
	args[7].string = "hi";
	n = format_printf(buf, sizeof(buf), "%d|%u|%lld|%llu|%f|%lf|%c|%s|%%", args, 8);
	CHECK(n == (qty_t)strlen(buf));
	check_str(buf, "-42|42|-1234567890123|18446744073709551615|1.5|0.1|Z|hi|%");

	{
		object_t a[2];
		a[0].u32 = 0xDEADBEEF;
		a[1].u32 = 0xDEADBEEF;
		n = format_printf(buf, sizeof(buf), "%x/%X", a, 2);
		CHECK(n == (qty_t)strlen(buf));
		check_str(buf, "deadbeef/DEADBEEF");
	}
	{
		object_t a[1];
		a[0].u64 = 0xDEADBEEFCAFEBABEULL;
		n = format_printf(buf, sizeof(buf), "%llx", a, 1);
		check_str(buf, "deadbeefcafebabe");
	}

	n = format_printf(buf, 4, "abcdef", 0, 0);
	CHECK(n == 6);
	check_str(buf, "abc");
	n = format_printf(0, 0, "abc", 0, 0);
	CHECK(n == 3);

	{
		object_t a[1];
		a[0].string = "";
		n = format_printf(buf, sizeof(buf), "[%s]", a, 1);
		check_str(buf, "[]");
	}
	{
		object_t a[1];
		a[0].s32 = 0;
		n = format_printf(buf, sizeof(buf), "%d", a, 1);
		check_str(buf, "0");
		a[0].string = 0;
		n = format_printf(buf, sizeof(buf), "%s", a, 1);
		check_str(buf, "(null)");
	}

	/* width / flags / precision */
	{
		object_t a[6];
		a[0].s32 = 42;
		a[1].s32 = -42;
		a[2].s32 = 7;
		a[3].s32 = 0;
		a[4].s32 = 0;
		a[5].s32 = -42;
		n = format_printf(buf, sizeof(buf), "|%5d|%-5d|%05d|%.3d|%.0d|%08d|", a, 6);
		CHECK(n == (qty_t)strlen(buf));
		check_str(buf, "|   42|-42  |00007|000||-0000042|");
	}
	{
		object_t a[5];
		a[0].f32 = 1.5f;
		a[1].f32 = 1.5f;
		a[2].f32 = 1.5f;
		a[3].f32 = 1.5f;
		a[4].f64 = 0.1;
		n = format_printf(buf, sizeof(buf), "|%.3f|%8.3f|%-8.3f|%08.3f|%.3lf|", a, 5);
		CHECK(n == (qty_t)strlen(buf));
		check_str(buf, "|1.500|   1.500|1.500   |0001.500|0.100|");
	}
	{
		object_t a[3];
		a[0].string = "hello";
		a[1].string = "hello";
		a[2].string = "hello";
		n = format_printf(buf, sizeof(buf), "|%8s|%-8s|%.2s|", a, 3);
		CHECK(n == (qty_t)strlen(buf));
		check_str(buf, "|   hello|hello   |he|");
	}
	{
		object_t a[2];
		a[0].s8 = 'A';
		a[1].s8 = 'B';
		n = format_printf(buf, sizeof(buf), "|%3c|%-3c|", a, 2);
		CHECK(n == (qty_t)strlen(buf));
		check_str(buf, "|  A|B  |");
	}
	{
		object_t a[2];
		a[0].u32 = 0x2A;
		a[1].u32 = 0x2A;
		n = format_printf(buf, sizeof(buf), "|%6x|%.4x|", a, 2);
		CHECK(n == (qty_t)strlen(buf));
		check_str(buf, "|    2a|002a|");
	}
	CHECK(format_printf(buf, sizeof(buf), "%2000d", 0, 0) == (qty_t)-1);
	CHECK(format_printf(buf, sizeof(buf), "%.65f", 0, 0) == (qty_t)-1);
	CHECK(format_printf(buf, sizeof(buf), "%.2c", 0, 0) == (qty_t)-1);

	CHECK(format_printf(buf, sizeof(buf), "%d", 0, 0) == (qty_t)-1);
	CHECK(format_printf(buf, sizeof(buf), "%q", 0, 0) == (qty_t)-1);
	CHECK(format_printf(buf, sizeof(buf), "abc%", 0, 0) == (qty_t)-1);
	CHECK(format_printf(buf, sizeof(buf), 0, 0, 0) == (qty_t)-1);
}

int main(void)
{
	test_dtos();
	test_utos();
	test_mtos();
	test_ftos();
	test_stod();
	test_stou();
	test_stof();
	test_stom();
	test_printf();
	if (failures)
	{
		printf("format tests: FAIL (%d)\n", failures);
		return 1;
	}
	printf("format tests: PASS\n");
	return 0;
}