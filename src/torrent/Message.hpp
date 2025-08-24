#include <cstddef>
#include <boost/asio.hpp>

enum MESSAGE_ID
{
	CHOKE,
	UNCHOKE,
	INTERESTED,
	NOT_INTERESTED,
	HAVE,
	BITFIELD,
	REQUEST,
	PIECE,
	CANCEL
};

struct Message {
  unsigned int length;
  MESSAGE_ID id;
  std::vector<char> payload;
};

class PeerSession {
  private:
    socket;
  public:
    PeerSession(std::string _ip, unsigned short _port);
    ~PeerSession();
    void open(std::string _ip, unsigned short _port);
    void close();
    void send(Message message);
    Message receive();
    bool handshake(std::string infoHash, std::string peerId);
};
