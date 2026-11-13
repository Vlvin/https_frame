
#include <arpa/inet.h>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

int sockfd = -1;

struct InitConfig {
  size_t max_connections;
};

// TODO: add https encryption using cert like let'sencrypt and lib as openssl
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
  address.sin_port = htons(8080);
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

int prone_write(int __fd, const void *__buf, size_t __n, int attempts) {
  int written = 0;
  if (attempts <= 0) {
    while (written < __n) {
      int written_now = write(__fd, __buf, __n);
      if (written_now < 0) {
        perror("loop write");
      } else {
        written += written_now;
      }
    }
  } else {
    size_t tries = 0;
    while (tries < attempts && written < __n) {
      int written_now = write(__fd, __buf, __n);
      if (written_now < 0) {
        perror("loop write");
      } else {
        written += written_now;
      }
      tries++;
    }
    if (tries == attempts) {
      perror("prone_write");
      return -1;
    }
  }
  return 0;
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
    char *req_p = request;
    char *request_type = strsep(&req_p, " ");
    char *query = strsep(&req_p, " ");

    printf("%s REQUEST TO %s\r\n%s %s %s\r\n", request_type, query, request_type, query, req_p);

    const char response[] = "HTTP/1.0 200 OK\r\n"
                            "Content-Type: text/html\r\n"
                            "\r\n"
                            "<!DOCTYPE html>\r\n"
                            "<title>MY PAGE</title>\r\n"
                            "<body>Hello there</body>\r\n";
    prone_write(userfd, response, sizeof(response), 10);
    // while (written < sizeof(response)) {
    //   int written_now = write(userfd, response, sizeof(response));
    //   if (written_now < 0) {
    //     perror("loop write");
    //     break;
    //   } else {
    //     written += written_now;
    //   }
    // }
    close(userfd);
  }
}

InitConfig iconf = {.max_connections = 30};

int main() {
  atexit((void (*)())quit);
  if (init(iconf) == false) {
    quit();
    return -1;
  }
  loop();
}
