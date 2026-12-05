#pragma once
class NetworkManager
{
public:
	static bool connect_to_server();
private:
    static bool InitializeXboxNetworking();
};
