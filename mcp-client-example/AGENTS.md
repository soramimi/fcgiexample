# mcp-client-example

## 概要

C++17 で書かれた MCP（Model Context Protocol）サーバーに対して JSON-RPC 2.0 ベースのリクエストを送信するコンソールアプリケーションです。

## 技術スタック

- **言語**: C++17
- **ビルドシステム**: qmake（Qt プロジェクト形式。ただし Qt ライブラリ自体には非依存）
- **ネットワーク**: 独自の `WebClient` / `InetClient` HTTP/HTTPS クライアント（socket ベースの独自実装。`curlclient` と共通 API で交換可能）
- **JSON**: 独自実装のヘッダオンリーストリーミングライブラリ `jstream`（Pull型パーサー + Writer）

## ディレクトリ構成

```
mcp-client-example/
├── src/
│   ├── main.cpp                     # エントリーポイント（MCP クライアント処理）
│   ├── common/
│   │   ├── jstream.h                # ヘッダオンリーJSONパーサー/ジェネレーター
│   │   └── base64.h                 # Base64ユーティリティ
│   └── inet/
│       ├── webclient.h / .cpp       # HTTP/HTTPSクライアント（socketベースの独自実装）
│       ├── inetclient.h / .cpp      # 抽象化されたネットワーククライアントインターフェース
│       ├── inetresolver.h / .cpp    # 名前解決関連
│       └── curlclient.h / .cpp      # curlラッパー
├── qmake/
│   └── mcp-client-example.pro       # qmakeプロジェクトファイル
└── .gitignore
```

## ビルド手順

```bash
qmake qmake\mcp-client-example.pro
nmake
```

## 実行

```bash
src\mcp-client-example.exe
```

## `main.cpp` の動作内容

1. `http://10.168.0.80:9000/mcp` へ `initialize` メソッドの JSON-RPC リクエストを POST
2. レスポンスヘッダーから `mcp-session-id` を取得し、以降のリクエストヘッダーに付加（改行文字検証あり）
3. `tools/call` メソッドで `add` ツール（引数 `a=13, b=29`）を呼び出し
4. `jstream::Reader` でサーバーからの JSON レスポンスを手動パースして表示

## エラー処理のポイント

- `post_and_print` 関数内で `http.error().what()` を stderr に出力
- HTTP レスポンスコードを検証（`2xx` 以外をエラー扱い）
- `content_data()` の `nullptr` チェック、`content_length() == 0` の警告出力
- JSON パースエラー検出（`jstream::Reader::has_error()` をパース終了後にチェック）
- `mcp-session-id` の改行文字（`\r`, `\n`）混入検証（HTTPヘッダーインジェクション対策）
- `InetClient::Error` にエラーコード enum（`Unknown`, `Network`, `SSL`, `HTTP`, `Protocol`, `Security`）を追加。`error().code()` で種別を取得可能

## WebClient ライブラリのセキュリティ・テスト強化

### chunked 転送のパーサー強化

- `receive_()` 内のストリーミング chunked パーサーを改良
  - chunk size の整数オーバーフロー防止
  - 単一 chunk サイズ上限（10MB）
  - chunk-extension（`;name=value`）対応
  - trailer ヘッダー対応
  - 行長上限（4096 バイト）
  - 不正文字・CRLF 欠落時に `InetClient::Error(Protocol)` を投げる
  - chunked 転送中の接続切断をエラーとして検出
- `decode_chunked()` を全面的に書き換え
  - 空ボディを正常として扱う
  - chunk-extension、trailer 対応
  - 復元後の総サイズ上限（100MB）
  - ポインタ計算の安全化（`end - ptr` による残長チェック）
  - ロケール非依存の16進変換

### TLS/SSL セキュリティ強化

- TLS 1.2 以上を強制（`SSL_CTX_set_min_proto_version(TLS1_2_VERSION)`）
- 証明書検証厳格モードを追加
  - `WebContext::set_strict_certificate_verification(bool)` で有効化
  - デフォルトは `false`（既存動作との互換性のため）
  - 有効時は証明書検証失敗で `InetClient::Error(Security)` を投げて接続を拒否

### HTTP ヘッダーインジェクション対策

- `InetClient::Request::add_header()` と `WebClient::add_header()` でヘッダー文字列に `\r`, `\n` が含まれる場合を拒否
- 拒否時は `InetClient::Error(Security)` を投げる

### 単体テスト

- `WebClient::self_test()` を追加
  - `decode_chunked()` の正常系・異常系を検証
  - ヘッダー改行文字検証をテスト
  - gtest 導入前の簡易マクロ（`ASSERT_EQ` / `ASSERT_NE` / `ASSERT_TRUE` / `ASSERT_FALSE`）を使用
- `main.cpp` の起動時に `WebClient::self_test()` を自動実行。失敗時はプロセスを `abort()` して終了

## リクエスト ID 管理

- `main` 関数内に `int request_id = 0;` を定義
- 各リクエスト送信時に `request_id++` で単純増加するシリアル番号を使用
- `add_tool()` 関数は `int id` を引数に受け取り、JSON-RPC の `id` フィールドに設定

## 注意点

- `main.cpp` 内のサーバーURL（`http://10.168.0.80:9000/mcp`）は実環境に依存したハードコードになっています
- 証明書検証厳格モードはデフォルトで無効です。HTTPS 接続時に厳密な証明書検証を行いたい場合は `WebContext::set_strict_certificate_verification(true)` を呼び出してください
- 起動時に `WebClient::self_test()` が自動実行されます。テスト失敗時はプロセスが異常終了します
