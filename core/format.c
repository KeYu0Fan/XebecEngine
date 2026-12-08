#include "format.h"
#if COM_USE(CONFIG_CORE_FORMAT)


#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <locale.h>
#include "core/mem.h"

PORT_HIDE static bool_t format_copy(void* buff, qty_t bsize, const char* src, qty_t len)
{
	if (len + 1 > bsize) return 0;
	if (len) mem_cpy(buff, src, len);
	((char*)buff)[len] = '\0';
	return 1;
}

PORT_HIDE static bool_t format_u64_dec(char* out, qty_t cap, u64_t v)
{
	char tmp[24];
	qty_t n = 0;
	qty_t i = 0;
	do
	{
		tmp[n++] = (char)('0' + (v % 10));
		v /= 10;
	} while (v);
	if (n + 1 > cap) return 0;
	while (n) out[i++] = tmp[--n];
	out[i] = '\0';
	return 1;
}

PORT_HIDE static bool_t format_s64_dec(char* out, qty_t cap, s64_t v)
{
	char tmp[24];
	qty_t n = 0;
	qty_t i = 0;
	bool_t neg = v < 0;
	u64_t mag;
	if (neg)
		mag = (u64_t)(-(v + 1)) + 1;
	else
		mag = (u64_t)v;
	do
	{
		tmp[n++] = (char)('0' + (mag % 10));
		mag /= 10;
	} while (mag);
	if (n + (neg ? 1 : 0) + 1 > cap) return 0;
	if (neg) out[i++] = '-';
	while (n) out[i++] = tmp[--n];
	out[i] = '\0';
	return 1;
}

PORT_HIDE static bool_t format_float_text(void* buff, qty_t bsize, double v, bool_t single)
{
	char tmp[64];
	int maxp = single ? 9 : 17;
	int p = 1;
	qty_t len = 0;
	if (isnan(v)) return format_copy(buff, bsize, "nan", 3);
	if (isinf(v))
		return format_copy(buff, bsize, signbit(v) ? "-inf" : "inf", signbit(v) ? 4 : 3);
	for (; p <= maxp; p++)
	{
		int n = snprintf(tmp, sizeof(tmp), "%.*g", p, v);
		if (n < 0 || n >= (int)sizeof(tmp)) return 0;
		if (single)
		{
			if ((float)strtod(tmp, 0) == (float)v) break;
		}
		else
		{
			if (strtod(tmp, 0) == v) break;
		}
	}
	/* 统一小数点, 避免依赖 locale 的逗号输出 */
	while (tmp[len])
	{
		if (tmp[len] == ',') tmp[len] = '.';
		len++;
	}
	return format_copy(buff, bsize, tmp, len);
}

PORT_API bool_t format_dtos(void* buff, qty_t bsize, const void* value, qty_t vsize)
{
	COM_RETURN(buff == 0 || bsize == 0 || value == 0 || vsize == 0, 0);
	switch (vsize)
	{
	case 1:
	{
		s8_t v;
		mem_cpy(&v, value, 1);
		return format_s64_dec((char*)buff, bsize, (s64_t)v);
	}
	case 2:
	{
		s16_t v;
		mem_cpy(&v, value, 2);
		return format_s64_dec((char*)buff, bsize, (s64_t)v);
	}
	case 4:
	{
		s32_t v;
		mem_cpy(&v, value, 4);
		return format_s64_dec((char*)buff, bsize, (s64_t)v);
	}
	case 8:
	{
		s64_t v;
		mem_cpy(&v, value, 8);
		return format_s64_dec((char*)buff, bsize, v);
	}
	default:
		return 0;
	}
}

PORT_API bool_t format_utos(void* buff, qty_t bsize, const void* value, qty_t vsize)
{
	COM_RETURN(buff == 0 || bsize == 0 || value == 0 || vsize == 0, 0);
	switch (vsize)
	{
	case 1:
	{
		u8_t v;
		mem_cpy(&v, value, 1);
		return format_u64_dec((char*)buff, bsize, (u64_t)v);
	}
	case 2:
	{
		u16_t v;
		mem_cpy(&v, value, 2);
		return format_u64_dec((char*)buff, bsize, (u64_t)v);
	}
	case 4:
	{
		u32_t v;
		mem_cpy(&v, value, 4);
		return format_u64_dec((char*)buff, bsize, (u64_t)v);
	}
	case 8:
	{
		u64_t v;
		mem_cpy(&v, value, 8);
		return format_u64_dec((char*)buff, bsize, v);
	}
	default:
		return 0;
	}
}

PORT_API bool_t format_ftos(void* buff, qty_t bsize, const void* value, qty_t vsize)
{
	COM_RETURN(buff == 0 || bsize == 0 || value == 0 || vsize == 0, 0);
	switch (vsize)
	{
	case 4:
	{
		f32_t v;
		mem_cpy(&v, value, 4);
		return format_float_text(buff, bsize, (double)v, 1);
	}
	case 8:
	{
		f64_t v;
		mem_cpy(&v, value, 8);
		return format_float_text(buff, bsize, (double)v, 0);
	}
	default:
		return 0;
	}
}

PORT_API bool_t format_mtos(void* buff, qty_t bsize, const void* value, qty_t vsize)
{
	static const char hex[] = "0123456789abcdef";
	qty_t i = 0;
	COM_RETURN(buff == 0 || bsize == 0 || value == 0 || vsize == 0, 0);
	if (vsize > (bsize - 1) / 2) return 0;
	for (; i < vsize; i++)
	{
		unsigned char v = ((const unsigned char*)value)[i];
		((char*)buff)[i * 2] = hex[v >> 4];
		((char*)buff)[i * 2 + 1] = hex[v & 0x0F];
	}
	((char*)buff)[vsize * 2] = '\0';
	return 1;
}

/* ---- 还原 ---- */

/* 取 len 以内的有效文本长度 遇到 '\0' 提前结束 */
PORT_HIDE static qty_t format_text_len(const char* text, qty_t len)
{
	qty_t i = 0;
	while (i < len && text[i]) i++;
	return i;
}
/* 十六进制字符转数值 非法返回 -1 */
PORT_HIDE static s32_t format_hex_digit(char c)
{
	if (c >= '0' && c <= '9') return c - '0';
	if (c >= 'a' && c <= 'f') return c - 'a' + 10;
	if (c >= 'A' && c <= 'F') return c - 'A' + 10;
	return -1;
}
/* 比较 text 的前 n 个字符是否等于 word 不区分大小写 */
PORT_HIDE static bool_t format_word(const char* text, qty_t n, const char* word)
{
	qty_t i = 0;
	while (i < n && word[i])
	{
		char a = text[i];
		char b = word[i];
		if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
		if (b >= 'A' && b <= 'Z') b = (char)(b - 'A' + 'a');
		if (a != b) return 0;
		i++;
	}
	return (i == n && word[i] == '\0') ? 1 : 0;
}
/* 校验十进制浮点文本 允许可选符号/nan/inf/小数/指数 */
PORT_HIDE static bool_t format_float_valid(const char* text, qty_t n, bool_t* special)
{
	qty_t i = 0;
	qty_t digits = 0;
	*special = 0;
	if (i < n && (text[i] == '+' || text[i] == '-')) i++;
	if (i == n) return 0;
	if (format_word(text + i, n - i, "nan") || format_word(text + i, n - i, "inf"))
	{
		*special = 1;
		return 1;
	}
	while (i < n && text[i] >= '0' && text[i] <= '9')
	{
		i++;
		digits++;
	}
	if (i < n && text[i] == '.')
	{
		i++;
		while (i < n && text[i] >= '0' && text[i] <= '9')
		{
			i++;
			digits++;
		}
	}
	if (digits == 0) return 0;
	if (i < n && (text[i] == 'e' || text[i] == 'E'))
	{
		qty_t exp = 0;
		i++;
		if (i < n && (text[i] == '+' || text[i] == '-')) i++;
		while (i < n && text[i] >= '0' && text[i] <= '9')
		{
			i++;
			exp++;
		}
		if (exp == 0) return 0;
	}
	return (i == n) ? 1 : 0;
}

PORT_API bool_t format_stod(void* value, qty_t vsize, const char* text, qty_t len)
{
	u64_t mag = 0;
	u64_t max = 0;
	u64_t minmag = 0;
	s64_t out = 0;
	qty_t i = 0;
	qty_t n = 0;
	bool_t neg = 0;
	COM_RETURN(value == 0 || text == 0, 0);
	if (vsize != 1 && vsize != 2 && vsize != 4 && vsize != 8) return 0;
	n = format_text_len(text, len);
	if (n == 0) return 0;
	if (text[0] == '-' || text[0] == '+')
	{
		neg = (text[0] == '-') ? 1 : 0;
		i = 1;
	}
	if (i == n) return 0;
	for (; i < n; i++)
	{
		u64_t d = 0;
		if (text[i] < '0' || text[i] > '9') return 0;
		d = (u64_t)(text[i] - '0');
		if (mag > (~(u64_t)0 - d) / 10) return 0;
		mag = mag * 10 + d;
	}
	max = (vsize == 8) ? 0x7FFFFFFFFFFFFFFFULL : (((u64_t)1 << (vsize * 8 - 1)) - 1);
	minmag = max + 1;
	if (neg)
	{
		if (mag > minmag) return 0;
		if (vsize == 8 && mag == minmag) out = -9223372036854775807LL - 1;
		else out = -(s64_t)mag;
	}
	else
	{
		if (mag > max) return 0;
		out = (s64_t)mag;
	}
	switch (vsize)
	{
	case 1:
	{
		s8_t v = (s8_t)out;
		mem_cpy(value, &v, 1);
		break;
	}
	case 2:
	{
		s16_t v = (s16_t)out;
		mem_cpy(value, &v, 2);
		break;
	}
	case 4:
	{
		s32_t v = (s32_t)out;
		mem_cpy(value, &v, 4);
		break;
	}
	default:
	{
		s64_t v = out;
		mem_cpy(value, &v, 8);
		break;
	}
	}
	return 1;
}

PORT_API bool_t format_stou(void* value, qty_t vsize, const char* text, qty_t len)
{
	u64_t mag = 0;
	u64_t max = 0;
	qty_t i = 0;
	qty_t n = 0;
	COM_RETURN(value == 0 || text == 0, 0);
	if (vsize != 1 && vsize != 2 && vsize != 4 && vsize != 8) return 0;
	n = format_text_len(text, len);
	if (n == 0) return 0;
	if (text[0] == '+') i = 1;
	else if (text[0] == '-') return 0;
	if (i == n) return 0;
	for (; i < n; i++)
	{
		u64_t d = 0;
		if (text[i] < '0' || text[i] > '9') return 0;
		d = (u64_t)(text[i] - '0');
		if (mag > (~(u64_t)0 - d) / 10) return 0;
		mag = mag * 10 + d;
	}
	max = (vsize == 8) ? ~(u64_t)0 : (((u64_t)1 << (vsize * 8)) - 1);
	if (mag > max) return 0;
	switch (vsize)
	{
	case 1:
	{
		u8_t v = (u8_t)mag;
		mem_cpy(value, &v, 1);
		break;
	}
	case 2:
	{
		u16_t v = (u16_t)mag;
		mem_cpy(value, &v, 2);
		break;
	}
	case 4:
	{
		u32_t v = (u32_t)mag;
		mem_cpy(value, &v, 4);
		break;
	}
	default:
	{
		u64_t v = mag;
		mem_cpy(value, &v, 8);
		break;
	}
	}
	return 1;
}

PORT_API bool_t format_stof(void* value, qty_t vsize, const char* text, qty_t len)
{
	char buf[64];
	qty_t n = 0;
	qty_t i = 0;
	char* end = 0;
	double d = 0;
	bool_t special = 0;
	const char* dp = 0;
	COM_RETURN(value == 0 || text == 0, 0);
	if (vsize != 4 && vsize != 8) return 0;
	n = format_text_len(text, len);
	if (n == 0 || n >= sizeof(buf)) return 0;
	if (!format_float_valid(text, n, &special)) return 0;
	mem_cpy(buf, text, n);
	buf[n] = '\0';
	/* 输出固定用小写点; 当前 locale 的小数点不是 '.' 时替换, 保证往返 */
	dp = localeconv()->decimal_point;
	if (dp && dp[0] != '.' && dp[1] == '\0')
	{
		for (i = 0; i < n; i++) if (buf[i] == '.') buf[i] = dp[0];
	}
	d = strtod(buf, &end);
	if (end != buf + n) return 0;
	if (vsize == 4)
	{
		f32_t v = (f32_t)d;
		if (!special && isinf(v)) return 0;
		mem_cpy(value, &v, 4);
	}
	else
	{
		if (!special && (isnan(d) || isinf(d))) return 0;
		mem_cpy(value, &d, 8);
	}
	return 1;
}

PORT_API bool_t format_stom(void* value, qty_t vsize, const char* text, qty_t len)
{
	qty_t n = 0;
	qty_t i = 0;
	COM_RETURN(value == 0 || text == 0 || vsize == 0, 0);
	if (vsize > ((qty_t)-1) / 2) return 0;
	n = format_text_len(text, len);
	if (n != vsize * 2) return 0;
	for (i = 0; i < n; i++)
	{
		if (format_hex_digit(text[i]) < 0) return 0;
	}
	for (i = 0; i < vsize; i++)
	{
		u8_t b = (u8_t)((format_hex_digit(text[i * 2]) << 4) | format_hex_digit(text[i * 2 + 1]));
		((u8_t*)value)[i] = b;
	}
	return 1;
}

/* ---- 格式化 ---- */

struct format_out
{
	char* buff;
	qty_t bsize;
	qty_t len;
	qty_t ok;
};

PORT_HIDE static void format_out_ch(struct format_out* o, char c)
{
	if (o->buff && o->len + 1 < o->bsize) o->buff[o->len] = c;
	o->len++;
}
PORT_HIDE static void format_out_text(struct format_out* o, const char* text, qty_t len)
{
	qty_t i = 0;
	for (; i < len; i++) format_out_ch(o, text[i]);
}
PORT_HIDE static bool_t format_out_arg(const object_t* value, qty_t count, qty_t* index, object_t* out)
{
	if (*index >= count) return 0;
	*out = value[*index];
	(*index)++;
	return 1;
}
PORT_HIDE static void format_u64_hex(char* out, qty_t cap, u64_t v, bool_t upper)
{
	static const char low[] = "0123456789abcdef";
	static const char up[] = "0123456789ABCDEF";
	const char* hex = upper ? up : low;
	char tmp[16];
	qty_t n = 0;
	qty_t i = 0;
	do
	{
		tmp[n++] = hex[v & 0x0F];
		v >>= 4;
	} while (v);
	if (n + 1 > cap)
	{
		out[0] = '\0';
		return;
	}
	while (n) out[i++] = tmp[--n];
	out[i] = '\0';
}
PORT_HIDE static void format_out_pad(struct format_out* o, char c, qty_t len)
{
	qty_t i = 0;
	for (; i < len; i++) format_out_ch(o, c);
}
/* 输出一个字段: 宽度/左对齐/零填充; 零填充时保留符号在数字前 */
PORT_HIDE static void format_out_field(struct format_out* o, const char* text, qty_t len, qty_t width, bool_t left, bool_t zero)
{
	qty_t pad = width > len ? width - len : 0;
	qty_t start = 0;
	if (left)
	{
		format_out_text(o, text, len);
		format_out_pad(o, ' ', pad);
		return;
	}
	if (zero)
	{
		if (len && (text[0] == '-' || text[0] == '+' || text[0] == ' '))
		{
			format_out_ch(o, text[0]);
			start = 1;
		}
		format_out_pad(o, '0', pad);
		format_out_text(o, text + start, len - start);
		return;
	}
	format_out_pad(o, ' ', pad);
	format_out_text(o, text, len);
}
/* 整数精度: 最少位数; prec=0 且值为 0 时输出空 */
PORT_HIDE static bool_t format_int_text(char* out, qty_t cap, const char* src, qty_t len, bool_t has_prec, qty_t prec, qty_t* out_len)
{
	qty_t sign = 0;
	qty_t digits = 0;
	qty_t zeros = 0;
	qty_t i = 0;
	qty_t n = 0;
	if (len && (src[0] == '-' || src[0] == '+' || src[0] == ' ')) sign = 1;
	digits = len - sign;
	if (has_prec)
	{
		if (prec == 0 && digits == 1 && src[sign] == '0') digits = 0;
		if (prec > digits) zeros = prec - digits;
	}
	n = sign + zeros + digits;
	if (n + 1 > cap) return 0;
	if (sign) out[i++] = src[0];
	while (zeros)
	{
		out[i++] = '0';
		zeros--;
	}
	if (digits) mem_cpy(out + i, src + sign, digits);
	i += digits;
	out[i] = '\0';
	*out_len = i;
	return 1;
}

PORT_API qty_t format_printf(char* buff, qty_t bsize, const char* fmt, object_t* value, qty_t count)
{
	struct format_out o;
	qty_t index = 0;
	qty_t i = 0;
	COM_RETURN(fmt == 0, (qty_t)-1);
	if (count && value == 0) return (qty_t)-1;
	o.buff = buff;
	o.bsize = bsize;
	o.len = 0;
	o.ok = 1;
	while (fmt[i])
	{
		if (fmt[i] != '%')
		{
			format_out_ch(&o, fmt[i]);
			i++;
			continue;
		}
		i++;
		if (fmt[i] == '%')
		{
			format_out_ch(&o, '%');
			i++;
			continue;
		}
		{
			bool_t left = 0;
			bool_t zero = 0;
			bool_t has_prec = 0;
			bool_t ll = 0;
			bool_t lf = 0;
			qty_t width = 0;
			qty_t prec = 0;
			char spec = 0;
			char tmp[512];
			char num[512];
			object_t arg;
			tmp[0] = '\0';
			num[0] = '\0';
			/* flags */
			while (fmt[i] == '-' || fmt[i] == '0')
			{
				if (fmt[i] == '-') left = 1;
				else zero = 1;
				i++;
			}
			/* width */
			while (fmt[i] >= '0' && fmt[i] <= '9')
			{
				width = width * 10 + (qty_t)(fmt[i] - '0');
				if (width > 1024)
				{
					o.ok = 0;
					break;
				}
				i++;
			}
			if (!o.ok) break;
			/* precision */
			if (fmt[i] == '.')
			{
				has_prec = 1;
				i++;
				while (fmt[i] >= '0' && fmt[i] <= '9')
				{
					prec = prec * 10 + (qty_t)(fmt[i] - '0');
					if (prec > 64)
					{
						o.ok = 0;
						break;
					}
					i++;
				}
				if (!o.ok) break;
			}
			/* length */
			if (fmt[i] == 'l')
			{
				if (fmt[i + 1] == 'l')
				{
					ll = 1;
					i += 2;
				}
				else if (fmt[i + 1] == 'f')
				{
					lf = 1;
					i += 1;
				}
			}
			spec = fmt[i];
			if (spec == '\0')
			{
				o.ok = 0;
				break;
			}
			i++;
			switch (spec)
			{
			case 'd':
			{
				const char* text = tmp;
				qty_t text_len = 0;
				qty_t out_len = 0;
				if (!format_out_arg(value, count, &index, &arg)) { o.ok = 0; break; }
				if (ll)
				{
					s64_t v = arg.s64;
					format_dtos(tmp, sizeof(tmp), &v, 8);
				}
				else
				{
					s32_t v = arg.s32;
					format_dtos(tmp, sizeof(tmp), &v, 4);
				}
				text_len = format_text_len(tmp, sizeof(tmp));
				if (has_prec)
				{
					if (!format_int_text(num, sizeof(num), tmp, text_len, 1, prec, &out_len))
					{
						o.ok = 0;
						break;
					}
					text = num;
					text_len = out_len;
				}
				format_out_field(&o, text, text_len, width, left, zero);
				break;
			}
			case 'u':
			{
				const char* text = tmp;
				qty_t text_len = 0;
				qty_t out_len = 0;
				if (!format_out_arg(value, count, &index, &arg)) { o.ok = 0; break; }
				if (ll)
				{
					u64_t v = arg.u64;
					format_utos(tmp, sizeof(tmp), &v, 8);
				}
				else
				{
					u32_t v = arg.u32;
					format_utos(tmp, sizeof(tmp), &v, 4);
				}
				text_len = format_text_len(tmp, sizeof(tmp));
				if (has_prec)
				{
					if (!format_int_text(num, sizeof(num), tmp, text_len, 1, prec, &out_len))
					{
						o.ok = 0;
						break;
					}
					text = num;
					text_len = out_len;
				}
				format_out_field(&o, text, text_len, width, left, zero);
				break;
			}
			case 'x':
			case 'X':
			{
				const char* text = tmp;
				qty_t text_len = 0;
				qty_t out_len = 0;
				if (!format_out_arg(value, count, &index, &arg)) { o.ok = 0; break; }
				{
					u64_t v = 0;
					if (ll) v = arg.u64;
					else v = (u64_t)arg.u32;
					format_u64_hex(tmp, sizeof(tmp), v, (spec == 'X') ? 1 : 0);
				}
				text_len = format_text_len(tmp, sizeof(tmp));
				if (has_prec)
				{
					if (!format_int_text(num, sizeof(num), tmp, text_len, 1, prec, &out_len))
					{
						o.ok = 0;
						break;
					}
					text = num;
					text_len = out_len;
				}
				format_out_field(&o, text, text_len, width, left, zero);
				break;
			}
			case 'f':
			{
				const char* text = tmp;
				qty_t text_len = 0;
				if (!format_out_arg(value, count, &index, &arg)) { o.ok = 0; break; }
				if (ll || lf)
				{
					f64_t v = arg.f64;
					if (has_prec)
					{
						int n = snprintf(tmp, sizeof(tmp), "%.*f", (int)prec, (double)v);
						if (n < 0 || n >= (int)sizeof(tmp)) { o.ok = 0; break; }
						text_len = (qty_t)n;
						{
							qty_t j = 0;
							for (; j < text_len; j++) if (tmp[j] == ',') tmp[j] = '.';
						}
					}
					else
					{
						format_ftos(tmp, sizeof(tmp), &v, 8);
						text_len = format_text_len(tmp, sizeof(tmp));
					}
				}
				else
				{
					f32_t v = arg.f32;
					if (has_prec)
					{
						int n = snprintf(tmp, sizeof(tmp), "%.*f", (int)prec, (double)v);
						if (n < 0 || n >= (int)sizeof(tmp)) { o.ok = 0; break; }
						text_len = (qty_t)n;
						{
							qty_t j = 0;
							for (; j < text_len; j++) if (tmp[j] == ',') tmp[j] = '.';
						}
					}
					else
					{
						format_ftos(tmp, sizeof(tmp), &v, 4);
						text_len = format_text_len(tmp, sizeof(tmp));
					}
				}
				format_out_field(&o, text, text_len, width, left, zero);
				break;
			}
			case 's':
			{
				const char* s = 0;
				qty_t text_len = 0;
				if (!format_out_arg(value, count, &index, &arg)) { o.ok = 0; break; }
				s = arg.string;
				if (s == 0) s = "(null)";
				text_len = format_text_len(s, (qty_t)-1);
				if (has_prec && prec < text_len) text_len = prec;
				format_out_field(&o, s, text_len, width, left, 0);
				break;
			}
			case 'c':
			{
				char c = 0;
				if (has_prec) { o.ok = 0; break; }
				if (!format_out_arg(value, count, &index, &arg)) { o.ok = 0; break; }
				c = (char)arg.s8;
				format_out_field(&o, &c, 1, width, left, 0);
				break;
			}
			default:
				o.ok = 0;
				break;
			}
			if (!o.ok) break;
		}
	}
	if (o.buff && o.bsize)
	{
		qty_t pos = (o.len < o.bsize) ? o.len : o.bsize - 1;
		o.buff[pos] = '\0';
	}
	return o.ok ? o.len : (qty_t)-1;
}


#else


PORT_API bool_t format_dtos(void* buff, qty_t bsize, const void* value, qty_t vsize) { ; }
PORT_API bool_t format_utos(void* buff, qty_t bsize, const void* value, qty_t vsize) { ; }
PORT_API bool_t format_ftos(void* buff, qty_t bsize, const void* value, qty_t vsize) { ; }
PORT_API bool_t format_mtos(void* buff, qty_t bsize, const void* value, qty_t vsize) { ; }
PORT_API bool_t format_stod(void* value, qty_t vsize, const char* text, qty_t len) { ; }
PORT_API bool_t format_stou(void* value, qty_t vsize, const char* text, qty_t len) { ; }
PORT_API bool_t format_stof(void* value, qty_t vsize, const char* text, qty_t len) { ; }
PORT_API bool_t format_stom(void* value, qty_t vsize, const char* text, qty_t len) { ; }
PORT_API qty_t format_printf(char* buff, qty_t bsize, const char* fmt, object_t* value, qty_t count) { ; }


#endif