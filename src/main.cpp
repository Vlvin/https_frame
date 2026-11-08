
#include <arpa/inet.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

int sockfd = -1;

#define CONNECTIONS_TO_ACCEPT 30

// TODO: add https encryption using cert like let'sencrypt and lib as openssl
bool init() {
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

  if (listen(sockfd, CONNECTIONS_TO_ACCEPT) != 0) {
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

const char response[] = "HTTP/1.0 200 OK\r\n"
                        "Content-Type: text/html\r\n"
                        "\r\n"
                        "<!DOCTYPE html>\r\n"
                        "<title>MY PAGE</title>\r\n"
                        "<body>Hello there</body>\r\n";

// TODO: handle path and request type
void loop() {
  while (1) {
    int userfd = accept(sockfd, NULL, NULL);
    if (userfd < 0) {
      perror("loop accept");
      continue;
    }
    char request[4096] = {0};
    read(userfd, request, 4095);
    printf("REQUEST:\r\n%s\r\n", request);
    int written = 0;
    while (written < sizeof(response)) {
      int written_now = write(userfd, response, sizeof(response));
      if (written_now < 0) {
        perror("loop write");
        break;
      } else {
        written += written_now;
      }
    }
    close(userfd);
  }
}

int main() {
  atexit((void (*)())quit);
  if (init() == false) {
    quit();
    return -1;
  }
  loop();
}
