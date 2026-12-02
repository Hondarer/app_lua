#include <testfw.h>

#include <lua.hpp>

#include <set>
#include <string>
#include <type_traits>

#define MOCK_LUA_RET(return_type, original_name, api_name, real_parameters, real_arguments, mock_parameters, \
                     mock_arguments, matchers) \
    using expected_##original_name##_fn = return_type(*) real_parameters; \
    static_assert(std::is_same<decltype(&api_name), expected_##original_name##_fn>::value, \
                  #api_name " のシグネチャが不一致です");
#define MOCK_LUA_VOID(return_type, original_name, api_name, real_parameters, real_arguments, mock_parameters, \
                      mock_arguments, matchers) \
    using expected_##original_name##_fn = return_type(*) real_parameters; \
    static_assert(std::is_same<decltype(&api_name), expected_##original_name##_fn>::value, \
                  #api_name " のシグネチャが不一致です");
#include <mock_lua_api_table.h>
#undef MOCK_LUA_VOID
#undef MOCK_LUA_RET

using expected_lua_pushfstring_fn = const char *(*)(lua_State *, const char *, ...);
using expected_lua_gc_fn = int (*)(lua_State *, int, ...);
using expected_luaL_error_fn = int (*)(lua_State *, const char *, ...);
static_assert(std::is_same<decltype(&lua_app_lua_pushfstring), expected_lua_pushfstring_fn>::value,
              "lua_pushfstring のシグネチャが不一致です");
static_assert(std::is_same<decltype(&lua_app_lua_gc), expected_lua_gc_fn>::value, "lua_gc のシグネチャが不一致です");
static_assert(std::is_same<decltype(&lua_app_luaL_error), expected_luaL_error_fn>::value,
              "luaL_error のシグネチャが不一致です");

static const char *const kExpectedExportNames[] = {
#define MOCK_LUA_RET(return_type, original_name, api_name, real_parameters, real_arguments, mock_parameters, \
                     mock_arguments, matchers) \
    #api_name,
#define MOCK_LUA_VOID(return_type, original_name, api_name, real_parameters, real_arguments, mock_parameters, \
                      mock_arguments, matchers) \
    #api_name,
#include <mock_lua_api_table.h>
#undef MOCK_LUA_VOID
#undef MOCK_LUA_RET
    "lua_app_lua_pushfstring",
    "lua_app_lua_gc",
    "lua_app_luaL_error",
};

// liblua_app の期待シンボルと実ライブラリの全エクスポートが一致することの確認
TEST(exportTest, lua_symbols_match_api_table)
{
    // Arrange
    // [状態] - mock_lua の API 表から期待する公開関数名を構築する。
    std::set<std::string> expected(std::begin(kExpectedExportNames), std::end(kExpectedExportNames));
#if defined(PLATFORM_WINDOWS)
    // [状態] - IDENT manifest シンボル名を期待値へ追加する。
    expected.insert(testing::identManifestSymbolName("liblua_app" TESTFW_SHARED_LIBRARY_EXTENSION));
#endif /* PLATFORM_WINDOWS */
    // [状態] - 検査対象を liblua_app の動的ライブラリとする。
    std::string path = findWorkspaceRoot() + "/app/lua/prod/lib/liblua_app" + TESTFW_SHARED_LIBRARY_EXTENSION;

    // Pre-Assert

    // Act
    // [手順] - path を指定して testing::getActualExportNames() を呼び出す。
    std::set<std::string> actual = testing::getActualExportNames(path);

    // Assert
    // [サブ手順参照 名前=testing.expectExportNamesMatch]
    testing::expectExportNamesMatch(expected,
                                    actual); // liblua_app のエクスポートに不足や想定外がないこと。
}
