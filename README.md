# lua

作業前に [作業規則](AGENTS.md) を確認してください。

このリポジトリ (ディレクトリ) は [c-modernization-kit](https://github.com/Hondarer/c-modernization-kit) の `app/lua` として管理される、個別アプリです。  
c-modernization-kit のワークスペース内 (`framework/makefw` 等と組み合わせた make ビルド環境) で利用することを前提としたアプリであり、本ディレクトリ単体ではビルドできません。

## 固有の公開 API 名で OS のライブラリと分離します

OS の同名ライブラリと同じプロセスで関数解決が混ざることを防ぐため、公開関数・変数と関数呼び出しマクロに `lua_app_` を付けます。  
たとえば `luaL_newstate` の利用側は `lua_app_luaL_newstate` を呼び出します。  
型名、定数、構造体フィールドは配布ライブラリの定義を使います。  
旧名の alias と mock ラッパーは提供しないため、既存の利用側はソースを更新して再ビルド・再リンクしてください。  
`dlsym()` と `GetProcAddress()` に渡す文字列も固有名へ変更します。

## 概要

[Lua](https://www.lua.org/) のコア VM・標準ライブラリ (`src/` 配下の `.c`/`.h`。`lua.c`/`luac.c` を除く) および公式インタープリター (`lua.c`) を、c-modernization-kit の makefw 規約に沿って取り込んだラッパー ライブラリです。  
Lua のリリース アーカイブを展開し、本体への変更は [パッチ](patches/README.md) 経由で適用します。  
バイトコード コンパイラ (`luac.c`) は取り込みません。

Lua を利用するプログラムの単体テスト向けに、Google Mock 対応の Lua API モックも含みます。

ビルド成果物は動的ライブラリと、`lua.c` から生成する `lua` コマンド (公式インタープリター) です。

- Linux: `liblua_app.so`
- Windows: `liblua_app.dll` およびリンク用の import library `liblua_app.lib`

静的ライブラリは生成しません。

`lua` コマンドは行編集オプション (`LUA_USE_READLINE`) を定義しない最小構成でビルドしており、`readline`/`editline` 等の外部ライブラリには依存しません。Linux ビルドでは、Lua 公式ビルドの `linux` ターゲットに合わせて `LUA_USE_LINUX` を定義しています。

C++ から利用する場合は、`lua.h` に `extern "C"` 宣言が含まれていないため、個別ヘッダーではなく `<lua.hpp>` を include してください (`test/src/integration/luaIntegrationTest/` を参照)。

本体が公開する `luaopen_*` 関数にも `lua_app_` を付けますが、外部 C モジュールの入口を探す `luaopen_<モジュール名>` の規則は維持します。  
本体の API を直接使う外部モジュールは、このワークスペースのヘッダーとライブラリで再ビルドしてください。

## パッケージの配置手順 (初回セットアップ)

本リポジトリは Lua のソース アーカイブ (tar.gz) を Git 管理下に手動配置する運用です。  
`app/lua/packages/` に、次の手順で取得した tar.gz を 1 つだけ配置してください。

```sh
curl -L -o app/lua/packages/lua-5.5.0.tar.gz \
  https://www.lua.org/ftp/lua-5.5.0.tar.gz
```

最新版は [https://www.lua.org/download.html](https://www.lua.org/download.html) でも確認できます。

配置後、`make` (または `make test`) を実行すると、`app/lua/bin_internal/extract_package.py` が自動的に `prod/include/`、`prod/libsrc/lua/`、`prod/src/cmd/lua/` へ展開します。  
展開先はいずれも生成物であり `.gitignore` 対象です。

展開に続けて、`app/lua/patches/` の unified diff を自動的に適用します。  
適用器は `framework/makefw/bin_internal/apply_patches.py` (app 間で共有する適用器) です。  
Lua 本体への変更はすべてこのパッチ経由で行い、展開直後のファイルを直接編集することはありません。  
パッチの一覧と個々の目的は [patches/README.md](patches/README.md) を参照してください。

`packages/` にアーカイブが存在しない状態で `make` を実行すると、ビルドはエラーで停止し、配置方法の案内が表示されます。

`packages/` に複数のアーカイブが存在する場合はエラーにはせず、ファイル名のバージョン番号が最も新しいものを自動的に採用します (バージョン番号が読み取れないファイルが混在する場合は、更新日時が最も新しいものを採用します)。  
この場合、採用されなかったアーカイブを削除するよう警告が表示されるので、単一ファイル運用に戻してください。

## バージョン更新手順

1. 新しいバージョンの tar.gz を取得し、`app/lua/packages/` に追加します。
2. 古いバージョンの tar.gz を削除します (`packages/` には常に 1 個のみを配置する運用)。
3. `make` を実行すると、`make_extract.stamp` に記録したアーカイブの情報と一致しないと判定され、自動的に再展開とパッチ適用が行われます。

パッチを追加または変更した場合も同じスタンプで検知されるため、`make clean` は不要です。

## ライセンス

Lua 本体は MIT License です。単体の `LICENSE` ファイルはアーカイブ内に同梱されておらず、`doc/readme.html` にライセンス条文が記載されています。詳細は [https://www.lua.org/license.html](https://www.lua.org/license.html) を参照してください。

`app/lua` 直下の `LICENSE` (MIT License) は、本ディレクトリのラッパー コード (`bin_internal/extract_package.py`、`makefile`/`makepart.mk` 等の手動作成ファイル) に対する著作権表示であり、Lua 本体 (`src/` 由来のファイル) には適用されません。

## サンプルとテスト

- `prod/src/cmd/lua/` : `lua.c` (生成物) から構築する公式インタープリター
- `test/src/integration/luaIntegrationTest/` : 動作テスト
- `test/src/libluaTest/mockLuaTest/` : Lua API モックの動作テスト
- `test/src/libluaTest/exportTest/` : API 表、IDENT manifest、実ライブラリの全エクスポートが一致することを検出するテスト

## Lua API モック

テスト対象ソースを `TEST_SRCS` に指定し、mock をリンクするテストの `makepart.mk` に `DEFINES += MOCK_LUA_ENABLE_CALLER` を追加します。  
これにより呼び出し元情報の注入を有効にし、実ライブラリを使うテストには注入しません。

mock の宣言と注入マクロは API 表から生成し、mock ライブラリのビルド前に自動更新します。  
生成済みの `test/include/mock_lua_overrides.h` は直接編集せず、通常 API 表と、可変長 API がある場合は専用の可変長 API 表を変更してください。

通常の API 呼び出しは差し替えヘッダーを通し、mock の先頭 3 引数へ呼び出し元のファイル名、行番号、関数名を渡します。  
`EXPECT_CALL` と `ON_CALL` でも、この 3 引数を実 API の引数より先に指定します。  
新しい固有名の関数アドレスを取得して関数ポインター経由で呼び出す場合も mock に到達しますが、呼び出し元は取得できないため、ファイル名と関数名は `"<unknown>"`、行番号は `0` になります。  
実委譲は app の固有シンボルだけを解決し、OS 側の旧名へ戻す探索は行いません。

Lua を利用するアプリの単体テストでは、`<mock_lua.h>` と `libmock_lua` を使用できます。  
テスト対象の `makepart.mk` では、`lua_app` の代わりに `mock_lua` をリンクします。  
`lua_app` と `mock_lua` を同時にリンクしないでください。Linux では実ライブラリの強シンボルが弱定義のモックを上書きし、`EXPECT_CALL` が効かなくなります。

```makefile
ifdef PLATFORM_WINDOWS
    DEFINES += LUA_CORE
endif

LIBS += mock_lua
```

Windows では、`LUA_CORE` により Lua の DLL import 宣言を無効にし、`mock_lua` が提供する実シンボルを参照します。  
`Mock_lua` を生成しない場合と、生成後に `EXPECT_CALL` や `ON_CALL` を設定しない場合は、動的ライブラリの実関数を呼び出します。  
実関数への委譲では、Linux の `LD_LIBRARY_PATH` または Windows の `PATH` から `liblua_app` を読み込みます。

振る舞いを変更するテストでは、`Mock_lua` を生成して `EXPECT_CALL` または `ON_CALL` を指定します。

```cpp
NiceMock<Mock_lua> mock_lua;
EXPECT_CALL(mock_lua, lua_app_luaL_newstate(_, _, _)).WillOnce(Return(nullptr));
```

実の `lua_State` を作らずに単体隔離する場合は、SUT が呼び出す関数をすべてスタブしてください。  
スタブしていない呼び出しは実関数へ委譲されるため、偽ポインターを渡すと実関数が失敗します。

`lua_app_lua_pushfstring`、`lua_app_lua_gc`、`lua_app_luaL_error` は、可変長引数を `va_list` としてモックへ渡します。  
引数の内容を照合しない場合は、該当する `va_list` 引数に `_` を指定してください。

Lua ヘッダーでマクロとして提供される API は、展開後に呼び出される関数をモックしてください。

Table: Lua API マクロと展開先関数

| マクロ | 展開先 |
|---|---|
| `lua_app_lua_pop` | `lua_app_lua_settop` |
| `lua_app_lua_tostring` | `lua_app_lua_tolstring` |
| `lua_app_lua_tonumber` | `lua_app_lua_tonumberx` |
| `lua_app_lua_pcall` | `lua_app_lua_pcallk` |
| `lua_app_lua_call` | `lua_app_lua_callk` |
| `lua_app_lua_newtable` | `lua_app_lua_createtable` |
| `lua_app_lua_pushcfunction` | `lua_app_lua_pushcclosure` |
| `lua_app_luaL_openlibs` | `lua_app_luaL_openselectedlibs` |
| `lua_app_luaL_dostring` | `lua_app_luaL_loadstring` と `lua_app_lua_pcallk` |
| `lua_app_luaL_dofile` | `lua_app_luaL_loadfilex` と `lua_app_lua_pcallk` |
| `lua_app_luaL_opt` | `lua_app_lua_type` による判定と、引数で受け取った関数 |

`lua_getextraspace` と `lua_app_luaL_addchar` などの Buffer マクロは、`lua_State` や `luaL_Buffer` の領域を直接操作します。  
偽ポインターを返す場合は、これらのマクロを使わないか、実オブジェクトを用意してください。
