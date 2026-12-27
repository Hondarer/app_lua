# packages

このディレクトリには、[lua.org の Download ページ](https://www.lua.org/download.html) から取得した Lua のソース アーカイブ (tar.gz) を配置します。

- ファイル名の例: `lua-5.5.1.tar.gz` (バージョン番号をファイル名に含めること)
- 常に 1 個のみを配置する運用とします。バージョン更新時は、古いアーカイブを削除し、新しいアーカイブに置き換えてください。
- `make` 実行時、`app/lua/bin_internal/extract_package.py` がここに配置された tar.gz を自動検出し、`prod/include/`, `prod/libsrc/lua/`, `prod/src/cmd/lua/` へ展開します。
- 万一複数のアーカイブが存在する場合はエラーにはせず、ファイル名のバージョン番号が最も新しいものを自動的に採用し、未採用のアーカイブを削除するよう警告を表示します。

## 配置しているアーカイブ

- 取得元: <https://www.lua.org/ftp/lua-5.5.1.tar.gz>
- バージョン: 5.5.1
- SHA-256: `1c4b4068d67061f2a2231ad2b5422e77acea1487ea9890f6320af614f4373dce`
- ライセンス: アーカイブ内の `src/lua.h` の末尾 (MIT License)

```sh
sha256sum app/lua/packages/lua-5.5.1.tar.gz
```

[配布元の一覧](https://www.lua.org/ftp/) にある SHA-256 と比べます。  
バージョンを更新するときは、この節のバージョンとハッシュ、ワークスペースの部品の一覧 (`app/c-modernization-kit/external-components.toml`) も同じ内容に更新します。

取得方法や配置手順の詳細は [../README.md](../README.md) を参照してください。
