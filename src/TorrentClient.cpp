#include <iostream>
#include "torrent/Torrent.hpp"

//constexpr auto torrent_file_path = "/home/peppe/Desktop/vlsi/cpp/torrent_client/doc/torrent_files/debian.torrent";
constexpr auto torrent_file_path = "/home/peppe/Desktop/vlsi/cpp/torrent_client/doc/torrent_files/2.torrent";
constexpr auto download_file_path = "/home/peppe/Desktop/vlsi/cpp/torrent_client/doc/torrent_files/download";
constexpr auto block_size = 16384;
constexpr auto requests_num = 5;
//constexpr auto torrent_hash = "fd0b069a57df2d5fc2f17529b384cb12eeb7e6da";
//constexpr auto torrent_hash = "\x95\x0d\x16\xd8\x12\x0b\x89\x6a\x12\xaf\x35\x42\xa2\xc9\xb0\x29\xdf\x95\xf5\x12";
constexpr auto dht_boostrap_node_ip = "67.215.246.10";
constexpr auto dht_boostrap_node_port = 6881;

int main()
{
  Torrent torrent(block_size, requests_num);
  torrent.download_new(torrent_file_path, dht_boostrap_node_ip, dht_boostrap_node_port, download_file_path);
  std::cout << "Download completed." << std::endl;
  return 0;
}
