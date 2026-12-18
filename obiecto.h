#ifndef _OBIECTO_H_
#define _OBIECTO_H_

// #define OBIECTO_IMPLEMENTATION

#ifdef OBIECTO_IMPLEMENTATION
#ifndef CYLIBX_IMPLEMENTATION
#define CYLIBX_IMPLEMENTATION
#endif // CYLIBX_IMPLEMENTATION
#endif // OBIECTO_IMPLEMENTATION

#include "./cylibx.h"

typedef enum _JSON_Type {
	JSON_NONE = 0,
	JSON_NULL,
	JSON_BOOL,
	JSON_NUMBER,
	JSON_ARRAY,
	JSON_OBJECT,
	JSON_STRING,
} JSON_Type;

typedef struct JSON JSON;

typedef struct _JSON_Pair {
	SView key;
	JSON* value;
} JSON_Pair;

struct JSON {
	JSON_Type type;
	union {
		bool boolean;
		double number;
		String string;
		JSON* array;
		JSON_Pair* object;
		struct {
			JSON_Pair* pairs;
			String* names;
			JSON* objects;
		} _object;
	} as;
};

JSON json_from_str(IAllocator* allocator, const String* str);
void sb_append_json(StrBuilder* sb, JSON* json);
String json_to_str(JSON* json, IAllocator* allocator);
void json_deinit(JSON* json, IAllocator* allocator);

#ifdef OBIECTO_IMPLEMENTATION

struct _JSON_Context {
	int x, y;
	bool failed;
};

#define JSON_EMPTY ((JSON){ .type = JSON_NONE, })

int _json_try_parse_null_len(SView view) {
	if (!sv_expect(view, sv_from("null"))) { return 0; }
	return 4;
}
JSON _json_try_parse_null(SView* view, struct _JSON_Context* ctx) {
	if (!_json_try_parse_null_len(*view)) {
		ctx->failed = true;
		return JSON_EMPTY;
	}
	*view = sv_tail(*view, 4);
	ctx->failed = false;
	ctx->x += 4;
	return (JSON) { .type = JSON_NULL, };
}
int _json_try_parse_boolean_len(SView view) {
	if (sv_expect(view, sv_from("true"))) { return 4; }
	if (sv_expect(view, sv_from("false"))) { return 5; }
	return 0;
}
JSON _json_try_parse_boolean(SView* view, struct _JSON_Context* ctx) {
	int ret = _json_try_parse_boolean_len(*view);
	if (!ret) {
		ctx->failed = true;
		return JSON_EMPTY;
	}
	*view = sv_tail(*view, ret);
	ctx->x += ret;
	ctx->failed = false;
	return (JSON) { .type = JSON_BOOL, .as.boolean = (ret == 4) };
}
int _json_try_parse_number_len(SView view) {
	int n = 0;
	if (view.length > 0 && view.data[0] == '-') {
		++n;
	}

	if (view.length > n && view.data[n] == '0') {
		++n;
	} else if (view.length > n && isdigit(view.data[n]) && view.data[n] != '0') {
		++n;
		while (view.length > n) {
			if (!isdigit(view.data[n])) { break; }
			++n;
		}
	} else {
		return 0;
	}

	if (view.length > n && view.data[n] == '.') {
		++n;
		bool at_least_one = false;
		while (view.length > n) {
			if (!isdigit(view.data[n])) {
				if (!at_least_one) { return 0; }
				break;
			}
			at_least_one = true;
			++n;
		}
	}

	if (view.length > n && (view.data[n] == 'e' || view.data[n] == 'E')) {
		++n;
		if (view.length > n && (view.data[n] == '+' || view.data[n] == '-')) {
			++n;
		}
		bool at_least_one = false;
		while (view.length > n) {
			if (!isdigit(view.data[n])) {
				if (!at_least_one) { return 0; }
				break;
			}
			at_least_one = true;
			++n;
		}
	}

	if (n == 0) { return 0; }

	return n;
}
JSON _json_try_parse_number(SView* view, struct _JSON_Context* ctx) {
	int ret = _json_try_parse_number_len(*view);
	if (!ret) {
		ctx->failed = true;
		return JSON_EMPTY;
	}
	bool status = false;
	double x = sv_to_lf(sv_head(*view, ret), &status);
	if (!status) {
		ctx->failed = true;
		return JSON_EMPTY;
	}
	*view = sv_tail(*view, ret);
	ctx->failed = false;
	ctx->x += ret;
	return (JSON) { .type = JSON_NUMBER, .as.number = x, };
}
int _json_try_parse_string_len(SView view) {
	int n = 0;
	if (view.length <= 0 || view.data[0] != '\"') {
		return 0;
	}
	++n;
	while (view.length > n) {
		char c = view.data[n];

		if (iscntrl(c)) { break; }

		if (c == '\\' && view.length > n + 1) {
			char c2 = view.data[n + 1];
			if (c2 == '\"' || c2 == '\\' || c2 == '/' || c2 == 'b' ||
					c2 == 'f' || c2 == 'n' || c2 == 'r' || c2 == 't') {
				n += 2;
				continue;
			} else if (c2 == 'u' && view.length > n + 5) {
				if (isxdigit(view.data[n + 2]) &&
					isxdigit(view.data[n + 3]) &&
					isxdigit(view.data[n + 4]) &&
					isxdigit(view.data[n + 5])) {
					n += 6;
					continue;
				}
			}
			break;
		}

		if (c == '\"') {
			++n;
			return n;
		}
		++n;
	}

	return 0;
}
JSON _json_try_parse_string(SView* view, IAllocator* allocator, struct _JSON_Context* ctx) {
	int ret = _json_try_parse_string_len(*view);

	if (!ret) {
		ctx->failed = true;
		return JSON_EMPTY;
	}

	JSON json = {
		.type = JSON_STRING,
		.as.string = str_from_n(allocator, view->data + 1, ret - 2),
	};
	*view = sv_tail(*view, ret);
	ctx->x += ret;
	ctx->failed = false;

	return json;
}
int _json_try_parse_array_len(SView view, int* obj_count);
JSON _json_try_parse_array(SView* view, IAllocator* allocator, struct _JSON_Context* ctx);
int _json_try_parse_object_len(SView view, int* obj_count);
JSON _json_try_parse_object(SView* view, IAllocator* allocator, struct _JSON_Context* ctx);
int _json_try_parse_array_len(SView view, int* obj_count) {
	int i = 0;
	if (!obj_count) { obj_count = &i; }

	int n = 0;
	if (view.length > 0 && view.data[0] == '[') {
		++n;
	} else {
		return 0;
	}

	bool expect_comma = false;
	while (view.length > n) {
		char c = view.data[n];
		if (c == ']') {
			++n;
			break;
		}
		if (isspace(c)) { ++n; continue; }

		if (expect_comma) {
			if (c == ',') {
				++n;
				expect_comma = false;
				continue;
			} else {
				return 0;
			}
		}

		SView tail = sv_tail(view, n);
		int len = _json_try_parse_null_len(tail);
		if (len) { goto add_len; }
		len = _json_try_parse_boolean_len(tail);
		if (len) { goto add_len; }
		len = _json_try_parse_number_len(tail);
		if (len) { goto add_len; }
		len = _json_try_parse_string_len(tail);
		if (len) { goto add_len; }
		len = _json_try_parse_array_len(tail, NULL);
		if (len) { goto add_len; }
		len = _json_try_parse_object_len(tail, NULL);
		if (len) { goto add_len; }

		return 0;
add_len:
		(*obj_count)++;
		n += len;
		expect_comma = true;
	}
	
	return n;
}
JSON _json_try_parse_array(SView* view, IAllocator* allocator, struct _JSON_Context* ctx) {
	int obj_count = 0;
	if (!_json_try_parse_array_len(*view, &obj_count)) {
		ctx->failed = true;
		return JSON_EMPTY;
	}

	if (view->length > 0 && view->data[0] == '[') {
		view->length--;
		view->data++;
	} else {
		assert(0 && "unreachable");
	}

	JSON* arr = NULL;
	if (obj_count) {
		arr_reserve_a(&arr, allocator, obj_count);
	}

	bool expect_comma = false;
	while (view->length > 0) {
		char c = view->data[0];
		if (c == ']') {
			view->length--;
			view->data++;
			break;
		}
		if (isspace(c)) { 
			view->length--;
			view->data++;
			continue;
		}

		if (expect_comma) {
			if (c == ',') {
				view->length--;
				view->data++;
				expect_comma = false;
				continue;
			} else {
				assert(0 && "unreachable");
			}
		}

		JSON temp = _json_try_parse_null(view, ctx);
		if (!ctx->failed) { goto append; }
		temp = _json_try_parse_boolean(view, ctx);
		if (!ctx->failed) { goto append; }
		temp = _json_try_parse_number(view, ctx);
		if (!ctx->failed) { goto append; }
		temp = _json_try_parse_string(view, allocator, ctx);
		if (!ctx->failed) { goto append; }
		temp = _json_try_parse_array(view, allocator, ctx);
		if (!ctx->failed) { goto append; }
		temp = _json_try_parse_object(view, allocator, ctx);
		if (!ctx->failed) { goto append; }
		assert(0 && "unreachable");
append:
		arr_append(&arr, temp);
		expect_comma = true;
	}
	
	ctx->failed = false;
	return (JSON) { .type = JSON_ARRAY, .as.array = arr, };
}
int _json_try_parse_object_len(SView view, int* obj_count) {
	int i = 0;
	if (!obj_count) { obj_count = &i; }

	int n = 0;
	if (view.length > 0 && view.data[0] == '{') {
		++n;
	} else {
		return 0;
	}

	bool expect_comma = false;
	bool expect_colon = false;
	bool expect_obj = false;
	while (view.length > n) {
		assert(!(expect_colon && expect_comma && expect_obj));
		if (view.data[n] == '}') {
			++n;
			break;
		}
			
		if (isspace(view.data[n])) {
			++n;
			continue;
		}

		if (expect_comma) {
			if (view.data[n] == ',') {
				++n;
				expect_comma = false;
				continue;
			} else {
				return 0;
			}
		}

		if (expect_colon) {
			if (view.data[n] == ':') {
				++n;
				expect_colon = false;
				expect_obj = true;
				continue;
			} else {
				return 0;
			}
		}

		int len = 0;

		if (!expect_obj) {
			len = _json_try_parse_string_len(sv_tail(view, n));
			if (len) { goto add_len_name; }
		} else {
			len = _json_try_parse_null_len(sv_tail(view, n));
			if (len) { goto add_len_obj; }
			len = _json_try_parse_boolean_len(sv_tail(view, n));
			if (len) { goto add_len_obj; }
			len = _json_try_parse_number_len(sv_tail(view, n));
			if (len) { goto add_len_obj; }
			len = _json_try_parse_string_len(sv_tail(view, n));
			if (len) { goto add_len_obj; }
			len = _json_try_parse_array_len(sv_tail(view, n), NULL);
			if (len) { goto add_len_obj; }
			len = _json_try_parse_object_len(sv_tail(view, n), NULL);
			if (len) { goto add_len_obj; }
		}

		return 0;

add_len_name:
		n += len;
		expect_colon = true;
		continue;

add_len_obj:
		(*obj_count)++;
		n += len;
		expect_comma = true;
		expect_obj = false;
	}

	return n;
}
JSON _json_try_parse_object(SView* view, IAllocator* allocator, struct _JSON_Context* ctx) {
	int obj_count = 0;
	if (!_json_try_parse_object_len(*view, &obj_count)) {
		ctx->failed = true;
		return JSON_EMPTY;
	}

	if (view->length > 0 && view->data[0] == '{') {
		view->length--;
		view->data++;
	} else {
		assert(0 && "unreachable");
	}

	JSON_Pair* pairs = NULL;
	String* names = NULL;
	JSON* objects = NULL;
	if (obj_count) {
		shm_set_allocator(&pairs, allocator);
		arr_reserve_a(&names, allocator, obj_count);
		arr_reserve_a(&objects, allocator, obj_count);
	}

	JSON name = { 0 };
	JSON value = { 0 };

	bool expect_comma = false;
	bool expect_colon = false;
	bool expect_obj = false;
	while (view->length > 0) {
		assert(!(expect_colon && expect_comma && expect_obj));
		if (view->data[0] == '}') {
			view->length--;
			view->data++;
			break;
		}
			
		if (isspace(view->data[0])) {
			view->length--;
			view->data++;
			continue;
		}

		if (expect_comma) {
			if (view->data[0] == ',') {
				view->length--;
				view->data++;
				expect_comma = false;
				continue;
			} else {
				assert(0 && "unreachable");
			}
		}

		if (expect_colon) {
			if (view->data[0] == ':') {
				view->length--;
				view->data++;
				expect_colon = false;
				expect_obj = true;
				continue;
			} else {
				assert(0 && "unreachable");
			}
		}

		int len = 0;

		if (!expect_obj) {
			name = _json_try_parse_string(view, allocator, ctx);
			if (!ctx->failed) { goto add_len_name; }
		} else {
			value = _json_try_parse_null(view, ctx);
			if (!ctx->failed) { goto add_len_obj; }
			value = _json_try_parse_boolean(view, ctx);
			if (!ctx->failed) { goto add_len_obj; }
			value = _json_try_parse_number(view, ctx);
			if (!ctx->failed) { goto add_len_obj; }
			value = _json_try_parse_string(view, allocator, ctx);
			if (!ctx->failed) { goto add_len_obj; }
			value = _json_try_parse_array(view, allocator, ctx);
			if (!ctx->failed) { goto add_len_obj; }
			value = _json_try_parse_object(view, allocator, ctx);
			if (!ctx->failed) { goto add_len_obj; }
		}

		assert(0 && "unreachable");

add_len_name:
		assert(name.type == JSON_STRING);

		arr_append(&names, name.as.string);

		view->length -= len;
		view->data += len;
		expect_colon = true;
		continue;

add_len_obj: 
		arr_append(&objects, value);
		JSON* val = objects + arr_len(objects) - 1;
		SView sv_name = str_to_sv(&name.as.string);
		shm_put(&pairs, sv_name, val);

		view->length += len;
		view->data += len;
		expect_comma = true;
		expect_obj = false;
	}

	assert(arr_len(names) == arr_len(objects) && arr_len(names) == shm_len(pairs) && arr_len(names) == obj_count);
	ctx->failed = false;
	return (JSON){
		.type = JSON_OBJECT,
		.as._object = {
			.names = names,
			.objects = objects,
			.pairs = pairs,
		},
	};
}

JSON _json_try_parse(SView* view, IAllocator* allocator, struct _JSON_Context* ctx) {
	*view = sv_trim_r(*view);

	while (view->length > 0) {
		if (isspace(view->data[0])) {
			if (view->data[0] != '\n') {
				++ctx->x;
			} else {
				ctx->x = 1;
				++ctx->y;
			}
			--view->length;
			++view->data;
			continue;
		} 
		break;
	}

	JSON json = _json_try_parse_null(view, ctx);
	if (!ctx->failed) { goto end; }
	json = _json_try_parse_boolean(view, ctx);
	if (!ctx->failed) { goto end; }
	json = _json_try_parse_number(view, ctx);
	if (!ctx->failed) { goto end; }
	json = _json_try_parse_string(view, allocator, ctx);
	if (!ctx->failed) { goto end; }
	json = _json_try_parse_array(view, allocator, ctx);
	if (!ctx->failed) { goto end; }
	json = _json_try_parse_object(view, allocator, ctx);
	if (!ctx->failed) { goto end; }

	return JSON_EMPTY;
end:
	if (view->length > 0) {
		json_deinit(&json, allocator);
		return JSON_EMPTY;
	}
	return json;
}

void json_deinit(JSON* json, IAllocator* allocator) {
	switch (json->type) {
		case JSON_NONE:
		case JSON_NULL:
		case JSON_BOOL:
		case JSON_NUMBER: break;
		case JSON_STRING: 
			str_deinit(&json->as.string);
			break;
		case JSON_ARRAY: {
			if (json->as.array) {
				JSON* arr = json->as.array;
				for (int i = 0; i < arr_len(arr); ++i) {
					json_deinit(&arr[i], allocator);
				}
				arr_deinit(&arr);
			}
		} break;
		case JSON_OBJECT: {
			if (json->as.object) {
				JSON_Pair* pairs = json->as._object.pairs;
				String* names = json->as._object.names;
				JSON* objects = json->as._object.objects;
				for (int i = 0; i < shm_len(pairs); ++i) {
					str_deinit(&names[i]);
					json_deinit(&objects[i], allocator);
				}
				shm_deinit(&pairs);
			}
		} break;
		default: assert(0 && "unreachable");
	}
}
JSON json_from_str(IAllocator* allocator, const String* str) {
	SView view = str_to_sv(str);
	struct _JSON_Context ctx = { 0 };
	JSON ret = _json_try_parse(&view, allocator, &ctx);
	if (ctx.failed) {
		return JSON_EMPTY;
	}
	return ret;
}
void sb_append_json(StrBuilder* sb, JSON* json) {
	switch (json->type) {
		case JSON_NONE: sb_append(sb, "<empty>"); break;
		case JSON_NULL: sb_append(sb, "null"); break;
		case JSON_BOOL: {
			if (json->as.boolean) {
				sb_append(sb, "true");
			} else {
				sb_append(sb, "false");
			}
		} break;
		case JSON_NUMBER: sb_append_fmt(sb, "%lf", json->as.number); break;
		case JSON_STRING: sb_append_fmt(sb, "\"%.*s\"", STR_SPREAD(&json->as.string)); break;
		case JSON_ARRAY: {
			if (json->as.array) {
				JSON* arr = json->as.array;
				bool first_printed = false;
				sb_append_fmt(sb, "[ ");
				for (int i = 0; i < arr_len(arr); ++i) {
					if (first_printed) {
						sb_append_fmt(sb, ", ");
					}
					sb_append_json(sb, &arr[i]);
					first_printed = true;
				}
				sb_append_fmt(sb, " ]");
			} else {
				sb_append_fmt(sb, "[ ]");
			}
		} break;
		case JSON_OBJECT: {
			if (json->as.object) {
				bool first_printed = false;
				sb_append_fmt(sb, "{ ");
				JSON_Pair* pairs = json->as.object;
				for (int i = 0; i < shm_len(pairs); ++i) {
					if (first_printed) {
						sb_append_fmt(sb, ", ");
					}
					sb_append_fmt(sb, "\"%.*s\": ", STR_SPREAD(&pairs[i].key));
					sb_append_json(sb, pairs[i].value);	
					first_printed = true;
				}
				sb_append_fmt(sb, " }");
			} else {
				sb_append(sb, "{ }");
			}
	    } break;
		default: assert(0 && "unreachable");
	}
}
String json_to_str(JSON* json, IAllocator* allocator) {
	ArenaAllocator arena = { 0 };
	IAllocator temp = arena_allocator(&arena);

	StrBuilder sb = { .allocator = &temp };
	sb_append_json(&sb, json);

	String ret = sb_to_str(&sb, allocator);
	a_deinit(&temp);
	return ret;
}

#endif // OBIECTO_IMPLEMENTATION

#endif // _OBIECTO_H_
