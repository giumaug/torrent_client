//At the moment only single torrent file
// https://github.com/jimporter/bencode.hpp
//g++ -ggdb -std=c++20 -I./inc ./src/torrent/Message.cpp -o Message -lcrypto

#include "torrent/Torrent.hpp"

int main() {
  constexpr auto testTorrent = "d8:announce41:http://bttracker.debian.org:6969/announce7:comment35:\"Debian CD from cdimage.debian.org\"13:creation datei1573903810e9:httpseedsl145:https://cdimage.debian.org/cdimage/release/10.2.0//srv/cdbuilder.debian.org/dst/deb-cd/weekly-builds/amd64/iso-cd/debian-10.2.0-amd64-netinst.iso145:https://cdimage.debian.org/cdimage/archive/10.2.0//srv/cdbuilder.debian.org/dst/deb-cd/weekly-builds/amd64/iso-cd/debian-10.2.0-amd64-netinst.isoe4:infod6:lengthi351272960e4:name31:debian-10.2.0-amd64-netinst.iso12:piece lengthi262144e6:pieces2:aaee";
  //announce_1("./doc/torrent_files/test.torrent");
  //announce_1("./doc/torrent_files/debian.torrent");
  
  Torrent torrent;
  torrent.download("/home/peppe/Desktop/vlsi/cpp/torrent_client/doc/torrent_files/debian.torrent");
  return 0;
}
