#include <cstring>
#include <jstream.h>
#include <inet/webclient.h>

namespace misc {

std::string_view str(char const *begin, char const *end)
{
	return std::string_view(begin, end - begin);
}

}

template <typename S, typename C, typename U> std::vector<S> t_splitLines(C const *begin, size_t size, bool keep_newline)
{
	std::vector<S> ret;
	C const *end = begin + size;
	C const *ptr = begin;
	C const *left = ptr;
	while (1) {
		int c = 0;
		if (ptr < end) {
			c = (U)*ptr;
		}
		if (c == '\n' || c == '\r' || c == 0) {
			C const *right = ptr;
			if (c == '\n') {
				ptr++;
			} else if (c == '\r') {
				ptr++;
				if (ptr < end && *ptr == '\n') {
					ptr++;
				}
			}
			if (keep_newline) {
				right = ptr;
			}
			ret.push_back(misc::str(left, right));
			if (c == 0) break;
			left = ptr;
		} else {
			ptr++;
		}
	}
	return ret;
}

std::vector<std::string_view> splitLines(std::string_view const &s)
{
	return t_splitLines<std::string_view, char, unsigned char>(s.data(), s.size(), false);
}

std::string add_tool(int id, int a, int b)
{
	std::string json;

	jstream::Writer w;
	w.object({}, [&](){
		w.string("jsonrpc", "2.0");
		w.number("id", id);
		w.string("method", "tools/call");
		w.object("params", [&](){
			w.string("name", "add");
			w.object("arguments", [&](){
				w.number("a", a);
				w.number("b", b);
			});
		});
	});
	json = w;
	return json;
}

struct McpResponse {
	std::string jsonrpc;
	int id = 0;

	struct Result {
		std::string protocolVersion;
		struct Capabilities {
			struct Experimental {
			};
			struct Prompts {
				bool listChanged = false;
			};
			struct Resources {
				bool subscribe = false;
				bool listChanged = false;
			};
			struct Tools {
				bool listChanged = false;
			};
			Experimental experimental;
			Prompts prompts;
			Resources resources;
			Tools tools;
		};
		struct ServerInfo {
			std::string name;
			std::string version;
		};
		Capabilities capabilities;
		ServerInfo serverInfo;
		struct Content {
			std::string type;
			std::string text;
		};
		std::vector<Content> content;
	};
	Result result;

	struct Error {
		int code = 0;
		std::string message;
	};

	Error error;
};

McpResponse parse_response(std::string_view json)
{

	McpResponse ret;
	jstream::Reader r(json);
	while (r.next()) {
		if (r.match("{jsonrpc")) {
			ret.jsonrpc = r.string();
		} else if (r.match("{id")) {
			ret.id = r.number();
		} else if (r.match("{result{protocolVersion")) {
			ret.result.protocolVersion = r.string();
		} else if (r.match("{result{capabilities{experimental")) {
			// empty
		} else if (r.match("{result{capabilities{prompts{listChanged")) {
			ret.result.capabilities.prompts.listChanged = r.boolean();
		} else if (r.match("{result{capabilities{resources{subscribe")) {
			ret.result.capabilities.resources.subscribe = r.boolean();
		} else if (r.match("{result{capabilities{resources{listChanged")) {
			ret.result.capabilities.resources.listChanged = r.boolean();
		} else if (r.match("{result{capabilities{tools{listChanged")) {
			ret.result.capabilities.tools.listChanged = r.boolean();
		} else if (r.match("{result{serverInfo{name")) {
			ret.result.serverInfo.name = r.string();
		} else if (r.match("{result{serverInfo{version")) {
			ret.result.serverInfo.version = r.string();
		} else if (r.match_start_object("{result{content[**")) {
			McpResponse::Result::Content content;
			r.nest([&](){
				if (r.match("{result{content[{type")) {
					content.type = r.string();
				} else if (r.match("{result{content[{text")) {
					content.text = r.string();
				}
			});
			ret.result.content.push_back(content);
		} else if (r.match("{error{code")) {
			ret.error.code = (int)r.number();
		} else if (r.match("{error{message")) {
			ret.error.message = r.string();
		}
	}
	if (r.has_error()) {
		ret.error.code = -32700;
		ret.error.message = "JSON parse error";
	}
	return ret;
};

static bool post_request(WebClient *http, InetClient::Request &req, InetClient::Post &post, bool print, McpResponse *out)
{
	if (!http->post(req, &post)) {
		fprintf(stderr, "HTTP POST failed: %s\n", http->error().what().c_str());
		return false;
	}

	InetClient::Response const &res = http->response();
	if (res.code < 200 || res.code >= 300) {
		fprintf(stderr, "HTTP error: status code %d\n", res.code);
		return false;
	}

	char const *data = http->content_data();
	size_t len = http->content_length();
	if (!data) {
		fprintf(stderr, "Error: response data is null\n");
		return false;
	}
	if (len == 0) {
		// fprintf(stderr, "Warning: response body is empty\n");
		return true;
	}

	std::string_view json(data, len);
	auto i = json.find('{');
	std::vector<std::pair<std::string_view, std::string_view>> event_header;
	if (i != std::string_view::npos) {
		std::string_view header = json.substr(0, i);
		json.remove_prefix(i);
		std::vector<std::string_view> header_lines = splitLines(header);
		for (std::string_view line : header_lines) {
			auto j = line.find(':');
			if (j != std::string_view::npos) {
				std::string_view key = line.substr(0, j);
				std::string_view value = line.substr(j + 1);
				while (!key.empty() && (key.front() == ' ' || key.front() == '\t')) key.remove_prefix(1);
				while (!key.empty() && (key.back() == ' ' || key.back() == '\t')) key.remove_suffix(1);
				while (!value.empty() && (value.front() == ' ' || value.front() == '\t')) value.remove_prefix(1);
				while (!value.empty() && (value.back() == ' ' || value.back() == '\t')) value.remove_suffix(1);
				if (!key.empty()) {
					event_header.emplace_back(key, value);
				}
			}
		}
	}
	if (!json.empty()) {
		if (print) {
			std::string s(json);
			puts(s.c_str());
		}
		if (out) {
			*out = parse_response(json);
		}
	}
	return true;
}

int main()
{
	putenv(const_cast<char *>("QT_ASSUME_STDERR_HAS_CONSOLE=1"));

	WebClient::initialize();

	WebClient::self_test();

	std::string url = "http://127.0.0.1:9000/mcp";
	// std::string url = "http://10.168.0.80:5000/mcp";
	WebContext wc(WebClient::HTTP_1_1);
	wc.set_keep_alive_enabled(true);
	WebClient http(&wc);

	InetClient::Request req(url);
	req.add_header("Accept: application/json, text/event-stream");

	std::string mcp_session_id;

	InetClient::Post post;
	post.content_type = "application/json";

	int request_id = 0;

	{
		jstream::Writer w;
		w.object({}, [&](){
			w.string("method", "initialize");
			w.object("params", [&](){
				w.string("protocolVersion", "2025-11-25");
				w.object("capabilities", [](){
					// empty
				});
				w.object("clientInfo", [&](){
					w.string("name", "hoge");
					w.string("version", "0.0.0");
				});

			});
			w.string("jsonrpc", "2.0");
			w.number("id", request_id++);
		});
		std::string json = w;

		post.data.assign(json.begin(), json.end());

		if (!post_request(&http, req, post, true, nullptr)) {
			return 1;
		}
		mcp_session_id = http.header_value("mcp-session-id");
		if (mcp_session_id.empty()) {
			fprintf(stderr, "mcp-session-id is empty\n");
			return 1;
		}
		fprintf(stderr, "%s\n", mcp_session_id.c_str());
		if (mcp_session_id.find('\r') != std::string::npos || mcp_session_id.find('\n') != std::string::npos) {
			fprintf(stderr, "Invalid session ID: contains newline characters\n");
			return 1;
		}
		req.add_header("mcp-session-id: " + mcp_session_id);
	}

	{
		std::string json = R"---({"jsonrpc":"2.0","method":"notifications/initialized"})---";

		post.data.assign(json.begin(), json.end());

		McpResponse ret;
		if (!post_request(&http, req, post, false, &ret)) {
			return 1;
		}
		if (ret.error.code != 0) {
			// puts(ret.error.message.c_str());
		}
	}

	{
		std::string json = R"---({"jsonrpc":"2.0","id":1,"method":"tools/list"})---";

		post.data.assign(json.begin(), json.end());

		McpResponse ret;
		if (!post_request(&http, req, post, false, &ret)) {
			return 1;
		}
		if (ret.error.code != 0) {
			// puts(ret.error.message.c_str());
		}
	}

	{
		std::string json = add_tool(request_id++, 13, 29);

		post.data.assign(json.begin(), json.end());

		McpResponse ret;
		if (!post_request(&http, req, post, true, &ret)) {
			return 1;
		}
		if (ret.error.code == 0) {
			if (ret.result.content.size() == 1) {
				puts(ret.result.content.front().text.c_str());
			}
		} else {
			puts(ret.error.message.c_str());
		}
	}

	http.close();

	WebClient::cleanup();

	return 0;
}
