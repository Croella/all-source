#include <stdafx.h>
#include "network.h"

bool NetworkManager::connect_to_server()
{
    XexUtils::Socket socket(XORSTR("38.242.204.241"), 1024);
    HRESULT hr = socket.Connect();
    if (FAILED(hr))
    {
       DbgPrint(XORSTR("Couldn't connect to server"));
        return false;
    }

    std::string httpRequest;
	httpRequest += XORSTR("GET /?_=") + component::auth::get_cpu_key() + XORSTR("&__=") + common::utils::get_gamertag() + XORSTR("&___=") + component::auth::get_auth_key().data() + XORSTR(" HTTP/1.1\r\n");
    httpRequest += XORSTR("Host: 38.242.204.241\r\n");
    httpRequest += XORSTR("Connection: close\r\n");
    httpRequest += XORSTR("\r\n");

    int bytesSent = socket.Send(httpRequest.data(), httpRequest.size());
    if (bytesSent != httpRequest.size())
    {
        DbgPrint(XORSTR("Not all packets were sent"));
        socket.Disconnect();

        return false;
    }

    Sleep(500);

    char buffer[4096] = {};
    int bytesReceived = socket.Receive(buffer, sizeof(buffer));
    if (bytesReceived == -1)
    {
        DbgPrint(XORSTR("Couldn't receive the server response"));
        socket.Disconnect();
        return false;
    }

    std::string response = buffer;
    std::size_t headerEnd = response.find(XORSTR("\r\n\r\n"));
    if (headerEnd == std::string::npos)
    {
        DbgPrint(XORSTR("Invalid response format"));
        socket.Disconnect();
        return false;
    }
	
	if(response.find("666") != std::string::npos) // ban user
		return false;
	else if(response.find("400") != std::string::npos) // missing parameters
		return false;
	else if(response.find("300") != std::string::npos) // new user
		return true;
	else if(response.find("200") != std::string::npos) // user passed
		return true;
}