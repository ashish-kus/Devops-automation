#include "json.hpp"
#include <array>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

using json = nlohmann::json;

std::string exec_cmd(const std::string &cmd) {
  std::array<char, 4096> buffer;
  std::string result;
  auto pipe =
      std::unique_ptr<FILE, int (*)(FILE *)>(popen(cmd.c_str(), "r"), pclose);
  if (!pipe)
    return "";
  while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr) {
    result += buffer.data();
  }
  return result;
}

int main(int argc, char **argv) {
  // optional: allow output path arg
  std::string out_path = "docksentry_report.json";
  if (argc >= 2)
    out_path = argv[1];

  // Get container IDs
  std::string ps_out = exec_cmd("docker ps -q");
  std::istringstream iss(ps_out);
  std::string id;
  std::vector<std::string> container_ids;
  while (std::getline(iss, id)) {
    if (!id.empty())
      container_ids.push_back(id);
  }

  json report = json::array();
  auto now = std::chrono::system_clock::now();
  std::time_t nowt = std::chrono::system_clock::to_time_t(now);

  // create a proper timestamp string
  std::ostringstream time_ss;
  time_ss << std::put_time(std::gmtime(&nowt), "%Y-%m-%dT%H:%M:%SZ");
  std::string timestamp = time_ss.str();

  for (const auto &cid : container_ids) {
    std::string out = exec_cmd("docker inspect " + cid);
    if (out.empty())
      continue;

    try {
      json info = json::parse(out);
      if (!info.is_array() || info.empty())
        continue;

      json i = info[0];
      json entry;

      entry["container_id"] = cid;
      entry["name"] = i.value("Name", std::string(""));
      if (entry["name"].is_string()) {
        std::string nm = entry["name"];
        if (!nm.empty() && nm[0] == '/')
          nm.erase(0, 1);
        entry["name"] = nm;
      }

      std::string user =
          i.value("Config", json::object()).value("User", std::string(""));
      entry["user"] = user;

      bool privileged =
          i.value("HostConfig", json::object()).value("Privileged", false);
      entry["privileged"] = privileged;

      entry["mounts"] = i.value("Mounts", json::array());
      entry["host_config"] = i.value("HostConfig", json::object());

      bool runs_as_root = (user.empty() || user == "0" || user == "root");
      entry["runs_as_root"] = runs_as_root;

      bool docker_sock = false;
      for (auto &m : entry["mounts"]) {
        if (m.is_object()) {
          std::string src = m.value("Source", "");
          std::string dst = m.value("Destination", "");
          if (src.find("docker.sock") != std::string::npos ||
              dst == "/var/run/docker.sock" || src == "/var/run/docker.sock") {
            docker_sock = true;
            break;
          }
        }
      }
      entry["docker_sock_mounted"] = docker_sock;

      std::string image =
          i.value("Config", json::object()).value("Image", std::string(""));
      bool uses_latest_tag = false;
      if (!image.empty()) {
        auto pos = image.rfind(':');
        if (pos != std::string::npos) {
          std::string tag = image.substr(pos + 1);
          if (tag == "latest")
            uses_latest_tag = true;
        }
      }
      entry["image"] = image;
      entry["uses_latest_tag"] = uses_latest_tag;

      int score = 100;
      if (privileged)
        score -= 50;
      if (runs_as_root)
        score -= 25;
      if (docker_sock)
        score -= 40;
      if (uses_latest_tag)
        score -= 10;
      if (score < 0)
        score = 0;

      entry["score"] = score;
      entry["scanned_at"] = timestamp;

      report.push_back(entry);
    } catch (const std::exception &e) {
      std::cerr << "Failed to parse inspect output for " << cid << ": "
                << e.what() << std::endl;
      continue;
    }
  }

  std::ofstream ofs(out_path);
  if (!ofs) {
    std::cerr << "Failed to open output file: " << out_path << std::endl;
    return 1;
  }

  ofs << std::setw(2) << report << std::endl;
  ofs.close();

  std::cout << "✅ Wrote report to " << out_path
            << " (containers scanned: " << container_ids.size() << ")\n";

  return 0;
}
