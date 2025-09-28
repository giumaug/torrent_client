#include <iostream>
#include "torrent/Torrent.hpp"

constexpr auto torrent_file_path = "/home/peppe/Desktop/vlsi/cpp/torrent_client/doc/torrent_files/debian.torrent";
constexpr auto client_ip = "127.0.0.1";
constexpr auto client_port = "6666";
constexpr auto block_size = 16384;
constexpr auto requests_num = 10;

int main()
{
  Torrent torrent(block_size, requests_num);
  torrent.announce(torrent_file_path, client_ip, client_port);
  torrent.download();
  std::cout << "Download completed." << std::endl;
  return 0;
}
