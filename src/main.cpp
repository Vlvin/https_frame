// my libs
#include "raii.h"
#include "safeunixfuns.h"

// regular libs
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <sstream>
#include <string>
#include <unistd.h>

// networking
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unordered_map>

// third party
#define SV_IMPLEMENTATION
#include <sv.h>

int sockfd = -1;

using param_map = std::unordered_map<std::string, std::string>;
using method_t = std::string;
using url_t = std::string;

struct ConnData {
  int connfd;
  method_t method;
  url_t url;
  param_map query;
};

using uri_t = std::string;
using route_fun_t = std::function<void(const ConnData &)>;
using routing_table_t = std::unordered_map<method_t, std::unordered_map<uri_t, route_fun_t>>;

void route(const method_t &method, const uri_t &uri, ConnData conndata);

struct InitConfig {
  size_t max_connections;
  size_t port;
};

// TODO: add https encryption using cert like let's encrypt and lib as openssl
bool init(InitConfig config) {
  bool ok = true;
  sockfd = socket(AF_INET, SOCK_STREAM, 0);
  if (sockfd < 0) {
    perror("init socket");
    ok = false;
  }
  struct sockaddr_in address;
  memset(&address, 0, sizeof(address));
  address.sin_family = AF_INET;
  address.sin_port = htons(config.port);
  address.sin_addr.s_addr = htons(INADDR_ANY);
  if (bind(sockfd, (struct sockaddr *)&address, sizeof(address)) == -1) {
    perror("init bind");
    ok = false;
  }

  if (listen(sockfd, config.max_connections) != 0) {
    perror("init listen");
    ok = false;
  }
  return ok;
}

bool quit() {
  bool ok = true;
  if (sockfd >= 0) {
    if (shutdown(sockfd, SHUT_RDWR) != 0) {
      perror("quit shutdown");
      ok = false;
    }
    if (close(sockfd) != 0) {
      perror("quit close");
      ok = false;
    }
    sockfd = -1;
  }
  return ok;
}

// TODO: handle path and request type
void loop() {
  while (1) {
    int userfd = accept(sockfd, NULL, NULL);
    if (userfd < 0) {
      perror("loop accept");
      continue;
    }
    char request[4096] = {0};
    ssize_t size = read(userfd, request, 4095);
    if (size < 0) {
      perror("loop read");
    }
    String_View req_sv = sv_from_cstr(request);
    String_View request_type_sv = sv_chop_by_delim(&req_sv, ' ');
    String_View query_sv = sv_chop_by_delim(&req_sv, ' ');
    // char *request_type = strsep(&req_p, " ");
    // char *query = strsep(&req_p, " ");

    printf(SV_Fmt " REQUEST TO " SV_Fmt "\r\n"
                  "%s"
                  "\r\n",
           SV_Arg(request_type_sv), SV_Arg(query_sv), request);
    {
      std::string method(std::string_view(request_type_sv.data, request_type_sv.count));
      std::string uri(std::string_view(query_sv.data, query_sv.count));
      route(method, uri, (ConnData){userfd, method, ""});
    }

    close(userfd);
  }
}

void greet(const ConnData &data) {
  const char response[] = "HTTP/1.0 200 OK\r\n"
                          "Content-Type: text/html\r\n"
                          "\r\n"
                          "<!DOCTYPE html>\r\n"
                          "<title>MY PAGE</title>\r\n"
                          "<body>Hello there</body>\r\n";
  prone_write(data.connfd, response, sizeof(response), 10);
}

void echo(const ConnData &data) {
  prone_write(data.connfd, data.url.c_str(), data.url.size(), 10);
}
void skibidi(const ConnData &data) {
  const char response[] = "HTTP/1.0 200 OK\r\n"
                          "Content-Type: text/html\r\n"
                          "\r\n"
                          "<!DOCTYPE html>\r\n"
                          "<title>Skibidi</title>\r\n"
                          "<body>Skibidi<br/>dop dop dop<br/>yes yes yes<br/>no no no</body>\r\n";
  prone_write(data.connfd, response, sizeof(response), 10);
}

routing_table_t routing_table = {{"GET", {{"/", greet}, {"/echo", echo}, {"/skibidi", skibidi}}}};

void error404(const ConnData &data) {
  const char response[] = "HTTP/1.0 404 ERROR\r\n"
                          "Content-Type: text/html\r\n"
                          "\r\n"
                          "<!DOCTYPE html>\r\n"
                          "<title>Error 404</title>\r\n"
                          "<body>Page Not Found</body>\r\n";
  prone_write(data.connfd, response, sizeof(response), 10);
}

void route(const method_t &method, const uri_t &uri, ConnData conndata) {
  std::string url;
  std::unordered_map<std::string, std::string> query;
  do {
    size_t pos = uri.find('?');
    if (pos == std::string::npos) {
      url = uri;
      break;
    }
    url = uri.substr(0, pos);
    std::stringstream params(uri.substr(pos + 1));
    std::string pair;
    while (std::getline(params, pair, '&')) {
      int delim_pos = pair.find('=');
      if (delim_pos == std::string::npos) {
        query.insert({pair, ""}); // flag
      } else {
        query.insert({pair.substr(0, delim_pos), pair.substr(delim_pos + 1)}); // param kv
      }
    }
  } while (0);
  if (conndata.url.size() == 0) {
    conndata.url = url;
    conndata.query = query;
  }

  auto request_fun = routing_table[method][url];
  if (request_fun) {
    request_fun(conndata);
  } else {
    error404(conndata);
  }
}

InitConfig iconf = {.max_connections = 30, .port = 8080};

int main() {
  RAII<void> _quit(quit);
  // HACK: since on every unhandled exception system calls terminate() I handle every unhandled exception
  try {
    if (init(iconf) == false) {
      quit();
      return -1;
    }
    loop();
  } // atexit((void (*)())quit);
  catch (std::exception &e) {
    std::cerr << "exit after throwing some exception" << std::endl;
    std::cerr << "what: " << e.what() << std::endl;
  }
}
