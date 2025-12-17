
#include <boost/asio.hpp>
#include <iostream>
#include <vector>
#include <queue>
#include "bencoding/bencode.hpp"
#include "Utils.hpp"
#include "Dht.hpp"

using boost::asio::ip::udp;

DhtNode::DhtNode(std::string _ip, uint16_t _port, std::string _id) : ip{_ip}, port{_port}, id{_id} {};
DhtPeer::DhtPeer(std::string _ip, uint16_t _port) : ip{_ip}, port{_port} {};

std::string makeNodeId()
{
  return doSha1(randomSequence(20, 33, 126));
}

NodePeer findPeers(std::string infoHash, std::string nodeId, std::string ip, unsigned short port)
{
  NodePeer nodePeer;
  try
  {
    std::string queryResponse = "";
    queryResponse.resize(16384);
    std::string query = bencode::encode(
        bencode::dict{
            {"t", "aa"},
            {"y", "q"},
            {"q", "get_peers"},
            {"a",
             bencode::dict{
                 {"id", bencode::string(nodeId)},
                 {"info_hash", bencode::string(infoHash)}}}});

    std::cout << "port is" << port << std::endl;
    udp::endpoint remote_endpoint = udp::endpoint(boost::asio::ip::make_address_v4(ip), port);
    boost::asio::io_context io_context;
    udp::socket socket(io_context);
    socket.open(udp::v4());
    socket.send_to(boost::asio::buffer(query), remote_endpoint);
    // socket.receive_from(boost::asio::buffer(queryResponse), remote_endpoint);
    // auto bencodedResponse = bencode::decode(queryResponse.data());

    boost::asio::steady_timer timer(io_context);
    std::vector<unsigned char> xxx(486);
    bool timeout_occurred = false;
    std::size_t read_data = 0;

    socket.async_receive_from(
      boost::asio::buffer(queryResponse), remote_endpoint,
        [&timeout_occurred, &read_data, &timer](const boost::system::error_code& ec, std::size_t bytes_recvd) 
        {
          if (!ec && !timeout_occurred) 
          {
            read_data = bytes_recvd;
            timer.cancel();
          }
        });
    timer.expires_after(std::chrono::milliseconds(500));
    timer.async_wait([&](const boost::system::error_code& ec) 
    {
      if (!ec) 
      {
        timeout_occurred = true;
        socket.cancel();
      }
    });
    //io_context.run();
    //while(read_data  == 0 && !timeout_occurred);
      std::thread run_thread([&]() {
      io_context.restart();
      io_context.run();
    });
    run_thread.join();

    //auto read_data = socket.receive_from(boost::asio::buffer(xxx), remote_endpoint);
    if (read_data > 0)
    {
      bool foundNode = false;
      queryResponse.resize(read_data);
      auto bencodedResponse = bencode::decode(queryResponse.begin(), queryResponse.end());
      auto keys = std::get<bencode::dict>(bencodedResponse["r"]);
      for (auto it = keys.begin(); it != keys.end(); ++it)
      {
        if (it->first == "nodes")
        {
          foundNode = true;
          std::vector<DhtNode> vDhtNodes;
          auto nodes = std::get<bencode::string>(it->second);
          std::vector<uint8_t> vNodes(nodes.begin(), nodes.end());
          for (auto it = vNodes.begin(); it != vNodes.end(); it += 26)
          {
            std::stringstream _ip;
            //std::string _nodeId(it, it + 19);
            std::string _nodeId = nodeId;
            _ip << (int)*(it + 20) << "." << (int)*(it + 21) << "." << (int)*(it + 22) << "." << (int)*(it + 23);
            uint16_t _port = *(it + 25) + (*(it + 24) << 8);
            DhtNode dhtNode(std::move(_ip.str()), _port, std::move(_nodeId));
            nodePeer.nodes.push_back(std::move(dhtNode));
          }
        }
        else if (it->first == "values")
        {
          std::vector<DhtPeer> vDhtPeers;
          auto peers = std::get<bencode::list>(it->second);
          for (auto it = peers.begin(); it != peers.end(); ++it)
          {
            std::string address = std::get<bencode::string>(*it);
            std::stringstream _ip;
            std::string _nodeId = nodeId;
            _ip << (unsigned int)(address[0] & 0xff)<< "." <<  (unsigned int)(address[1] & 0xff) << "." <<  (unsigned int)(address[2] & 0xff)<< "." <<  (unsigned int)(address[3] & 0xff);
            uint16_t _port =  (((unsigned int)(address[4] & 0xff)) << 8) +  (unsigned int)(address[5] & 0xff);
            //ONLY DEBUG!!!!!!!!!!!!
            //if (_port != 24892 &&
            //     _ip.str() != "109.228.58.147")
            {
              DhtPeer dhtPeer(std::move(_ip.str()), _port);
              nodePeer.peers.push_back(std::move(dhtPeer));
            }
          }
        }
      }
      if (!foundNode)
      {
        std::cout << "Nothing here!!!" << std::endl;
      }
    }
  }
  catch (std::exception &e)
  {
  
  }
  return nodePeer;
}

//---------------------------------------------------------------------------------
/*
const char* DHT_HOST = "router.bittorrent.com";
const int DHT_PORT = 6881;
const size_t HASH_LENGTH = 20;

const std::vector<uint8_t> TARGET_INFO_HASH = {
    0x86, 0xF9, 0x9C, 0x94, 0x20, 0x06, 0x37, 0xF3, 0x88, 0x83,
    0x6C, 0x45, 0x11, 0xD1, 0x2F, 0x28, 0x48, 0x52, 0xF8, 0xDE
};

const std::vector<uint8_t> MY_NODE_ID = {
    0xAB, 0xCD, 0xEF, 0x01, 0x23, 0x45, 0x67, 0x89, 0xAA, 0xBB,
    0xCC, 0xDD, 0xEE, 0xFF, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66
};

std::vector<uint8_t> construct_get_peers_query() {
    if (MY_NODE_ID.size() != HASH_LENGTH || TARGET_INFO_HASH.size() != HASH_LENGTH) {
        std::cerr << "Error: Node ID and InfoHash must be 20 bytes." << std::endl;
        return {};
    }

    std::string start = "d1:ad2:id20:";
    std::string mid = "9:info_hash20:";
    std::string end = "e1:q9:get_peers1:t2:aa1:y1:qe";

    std::vector<uint8_t> msg;

    msg.insert(msg.end(), start.begin(), start.end());

    msg.insert(msg.end(), MY_NODE_ID.begin(), MY_NODE_ID.end());

    msg.insert(msg.end(), mid.begin(), mid.end());

    msg.insert(msg.end(), TARGET_INFO_HASH.begin(), TARGET_INFO_HASH.end());

    msg.insert(msg.end(), end.begin(), end.end());

    return msg;
}

int findPeers()
{
  std::vector<uint8_t> query_msg = construct_get_peers_query();
    if (query_msg.empty()) return 1;

    struct addrinfo hints, *res;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET; // IPv4
    hints.ai_socktype = SOCK_DGRAM; // UDP

    if (getaddrinfo(DHT_HOST, std::to_string(DHT_PORT).c_str(), &hints, &res) != 0) {
        perror("getaddrinfo failed");
        return 1;
    }

    int sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (sockfd < 0) {
        perror("socket failed");
        freeaddrinfo(res);
        return 1;
    }

    ssize_t sent_bytes = sendto(sockfd, query_msg.data(), query_msg.size(), 0, res->ai_addr, res->ai_addrlen);
    if (sent_bytes < 0) {
        perror("sendto failed");
        close(sockfd);
        freeaddrinfo(res);
        return 1;
    }

    std::cout << "✅ Sent " << sent_bytes << " bytes 'get_peers' query to "
              << DHT_HOST << ":" << DHT_PORT << std::endl;

    std::vector<uint8_t> response_buffer(4096);
    socklen_t addr_len = res->ai_addrlen;

    struct timeval tv;
    tv.tv_sec = 5;
    tv.tv_usec = 0;
    if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) < 0) {
        perror("setsockopt failed");
    }

    std::cout << "Awaiting response..." << std::endl;

    ssize_t recv_bytes = recvfrom(sockfd, response_buffer.data(), response_buffer.size(), 0, res->ai_addr, &addr_len);

    if (recv_bytes < 0) {
        if (errno == EWOULDBLOCK || errno == EAGAIN) {
            std::cerr << "❌ Timeout: No response received." << std::endl;
        } else {
            perror("recvfrom failed");
        }
    } else if (recv_bytes == 0) {
        std::cout << "Received 0 bytes (connection closed/empty packet)." << std::endl;
    } else {
        std::cout << "✅ Received " << recv_bytes << " bytes response." << std::endl;

      auto begin = response_buffer.begin();
      auto end = response_buffer.begin() + recv_bytes;

      //--------------ok-------------------
      //auto bencodedResponse = bencode::decode(begin, end);
      //auto rDict= bencodedResponse["r"];
      //auto  nodes= std::get<bencode::string>(rDict["nodes"]);
      //------------------------------------

      auto bencodedResponse = bencode::decode(begin, end);
      auto keys = std::get<bencode::dict>(bencodedResponse["r"]);
      for (auto it = keys.begin(); it != keys.end(); ++it)
      {
        if (it->first == "nodes")
        {
          std::cout << "bingo!!!" << std::endl;
          auto nodes = std::get<bencode::string>(it->second);
          std::vector<unsigned char> vNodes(nodes.begin(), nodes.end());


        }
      }
        for(size_t i = 0; i < (size_t)recv_bytes; ++i) {

                std::cout << "[" << std::hex << std::setw(2) << std::setfill('0') << (int)response_buffer[i] << "]";
        }
    }
    close(sockfd);
    freeaddrinfo(res);
}
*/
