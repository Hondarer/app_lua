#define MOCK_LUA_DISABLE_CALLER_INJECTION
#include <mock_lua.h>
#undef MOCK_LUA_DISABLE_CALLER_INJECTION

#include <mock_trace.h>

Mock_lua *_mock_lua = nullptr;

#if !defined(_WIN32)
    #define MOCK_LUA_IMPL(return_type, name, ...) MOCK_WEAK_IMPL(return_type, name, __VA_ARGS__)
#else
    #define MOCK_LUA_IMPL(return_type, name, ...) extern "C" return_type name(__VA_ARGS__)
#endif

#define MOCK_LUA_EXPAND(...) __VA_ARGS__

#define MOCK_LUA_RETURN_IMPL(return_type, api_name, parameters, arguments, mock_parameters, mock_arguments) \
    return_type delegate_real_##api_name mock_parameters \
    { \
        (void)caller_file; \
        (void)caller_line; \
        (void)caller_function; \
        static auto real_fn = \
            reinterpret_cast<decltype(&api_name)>(resolveSharedSymbolOrExit(kLibLuaName, #api_name)); \
        return real_fn arguments; \
    } \
    MOCK_LUA_IMPL(return_type, api_name, MOCK_LUA_EXPAND parameters) \
    { \
        const char *caller_file = "<unknown>"; \
        const int caller_line = 0; \
        const char *caller_function = "<unknown>"; \
        return mock_##api_name mock_arguments; \
    }

#define MOCK_LUA_RET(return_type, original_name, api_name, parameters, arguments, mock_parameters, mock_arguments, \
                     matchers) \
    MOCK_LUA_RETURN_IMPL(return_type, api_name, parameters, arguments, mock_parameters, mock_arguments) \
    extern "C" return_type mock_##api_name mock_parameters \
    { \
        const testfw::MockTrace trace = testfw::MockTraceFunction(#api_name).withCaller mock_arguments; \
        return_type return_value; \
        if (auto mock_call = TESTFW_MOCK_ACQUIRE(_mock_lua); mock_call) \
            return_value = mock_call->api_name mock_arguments; \
        else \
            return_value = delegate_real_##api_name mock_arguments; \
        trace.finish(return_value); \
        return return_value; \
    }

#define MOCK_LUA_NORETURN(return_type, original_name, api_name, parameters, arguments, mock_parameters, \
                          mock_arguments, matchers) \
    MOCK_LUA_RETURN_IMPL(return_type, api_name, parameters, arguments, mock_parameters, mock_arguments) \
    extern "C" return_type mock_##api_name mock_parameters \
    { \
        /* 呼び出しから戻らないため、先に記録する。 */ \
        testfw::MockTraceFunction(#api_name).withCaller mock_arguments.finish(); \
        if (auto mock_call = TESTFW_MOCK_ACQUIRE(_mock_lua); mock_call) \
        { \
            (void)mock_call->api_name mock_arguments; \
        } \
        /* 実体は longjmp で戻らないため、ガードを解放してから呼ぶ。 */ \
        return delegate_real_##api_name mock_arguments; \
    }

#define MOCK_LUA_VOID(return_type, original_name, api_name, parameters, arguments, mock_parameters, mock_arguments, \
                      matchers) \
    return_type delegate_real_##api_name mock_parameters \
    { \
        (void)caller_file; \
        (void)caller_line; \
        (void)caller_function; \
        static auto real_fn = \
            reinterpret_cast<decltype(&api_name)>(resolveSharedSymbolOrExit(kLibLuaName, #api_name)); \
        real_fn arguments; \
    } \
    MOCK_LUA_IMPL(return_type, api_name, MOCK_LUA_EXPAND parameters) \
    { \
        const char *caller_file = "<unknown>"; \
        const int caller_line = 0; \
        const char *caller_function = "<unknown>"; \
        mock_##api_name mock_arguments; \
    } \
    extern "C" return_type mock_##api_name mock_parameters \
    { \
        const testfw::MockTrace trace = testfw::MockTraceFunction(#api_name).withCaller mock_arguments; \
        if (auto mock_call = TESTFW_MOCK_ACQUIRE(_mock_lua); mock_call) \
            mock_call->api_name mock_arguments; \
        else \
            delegate_real_##api_name mock_arguments; \
        trace.finish(); \
    }

#include <mock_lua_api_table.h>

#undef MOCK_LUA_NORETURN
#undef MOCK_LUA_VOID
#undef MOCK_LUA_RET
#undef MOCK_LUA_RETURN_IMPL
#undef MOCK_LUA_EXPAND
#undef MOCK_LUA_IMPL

Mock_lua::Mock_lua()
{
#define MOCK_LUA_RET(return_type, original_name, api_name, parameters, arguments, mock_parameters, mock_arguments, \
                     matchers) \
    ON_CALL(*this, api_name matchers).WillByDefault(delegate_real_##api_name);
#define MOCK_LUA_VOID(return_type, original_name, api_name, parameters, arguments, mock_parameters, mock_arguments, \
                      matchers) \
    ON_CALL(*this, api_name matchers).WillByDefault(delegate_real_##api_name);
#define MOCK_LUA_NORETURN(return_type, original_name, api_name, parameters, arguments, mock_parameters, \
                          mock_arguments, matchers) \
    ON_CALL(*this, api_name matchers).WillByDefault(Return(0));
#include <mock_lua_api_table.h>
#undef MOCK_LUA_NORETURN
#undef MOCK_LUA_VOID
#undef MOCK_LUA_RET

    ON_CALL(*this, lua_app_lua_pushfstring(_, _, _, _, _, _)).WillByDefault(delegate_real_lua_app_lua_pushfstring);
    ON_CALL(*this, lua_app_lua_gc(_, _, _, _, _, _)).WillByDefault(delegate_real_lua_app_lua_gc);
    ON_CALL(*this, lua_app_luaL_error(_, _, _, _, _, _)).WillByDefault(Return(0));
    TESTFW_REGISTER_MOCK_INSTANCE(_mock_lua);
}

Mock_lua::~Mock_lua()
{
    TESTFW_UNREGISTER_MOCK_INSTANCE(_mock_lua);
}
