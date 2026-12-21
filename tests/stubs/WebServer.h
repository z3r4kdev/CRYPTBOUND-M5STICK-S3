// Stub do WebServer: os testes chamam os handlers com argumentos falsos.
#pragma once
#include "Arduino.h"
#include <map>
#include <functional>
class WebServer {
 public:
  explicit WebServer(int) {}
  void on(const char* path, std::function<void()> fn) { routes[path] = fn; }
  void onNotFound(std::function<void()> fn) { notFound = fn; }
  void begin() {}
  void stop() {}
  void handleClient() {}
  String arg(const char* k) { auto it = args.find(k);
    return it == args.end() ? String("") : String(it->second); }
  void send(int code, const char*, const char* body = "") {
    lastCode = code; lastBody = body ? body : ""; }
  void send_P(int code, const char*, const char*) { lastCode = code; }
  void sendHeader(const char* k, const char* v, bool = false) {
    lastHeaders[k] = v ? v : ""; }
  // usado pelos testes
  void request(const std::string& path, std::map<std::string, std::string> a) {
    args = a; auto it = routes.find(path);
    if (it != routes.end()) it->second(); else if (notFound) notFound();
  }
  std::map<std::string, std::function<void()>> routes;
  std::function<void()> notFound;
  std::map<std::string, std::string> args;
  int lastCode = 0;
  std::string lastBody;
  std::map<std::string, std::string> lastHeaders;
};
