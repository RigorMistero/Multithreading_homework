#include <iostream>
#include <thread>
#include <mutex>
#include <chrono>
#include <atomic>

class BankQueue 
{
private:
    int clients_count;
    int max_clients;
    std::mutex mtx;
    std::atomic<bool> clients_done{ false }; // No more clients

public:
    BankQueue(int max) : clients_count(0), max_clients(max) {}

    bool addClient() 
    {
        std::lock_guard<std::mutex> lock(mtx);
        if (clients_count < max_clients) 
        {
            ++clients_count;
            std::cout << "[Client] New Client. " << clients_count <<  " in queue : " << std::endl;
                
            return true;
        }
        else 
        {
            std::cout << "[Client] Queue is full! Maximum: "
                << max_clients << std::endl;
            return false;
        }
    }

    bool serveClient() 
    {
        std::lock_guard<std::mutex> lock(mtx);
        if (clients_count > 0) 
        {
            --clients_count;
            std::cout << "[Operator] Client served. In queue: "
                << clients_count << std::endl;
            return true;
        }
        else 
        {
            std::cout << "[Operator] Queue empty, client awaited..." << std::endl;
            return false;
        }
    }

    int getCount() 
    {
        std::lock_guard<std::mutex> lock(mtx);
        return clients_count;
    }

    void setClientsDone() 
    {
        clients_done = true;
    }

    bool isClientsDone() 
    {
        return clients_done;
    }
};

void clientFunction(BankQueue& queue, int total_clients) 
{
    int clients_added = 0;

    while (clients_added < total_clients) 
    {
        if (queue.addClient()) 
        {
            ++clients_added;
        }
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    queue.setClientsDone();
    std::cout << "[Client] All clients arrived, terminating service" << std::endl;
}

void operatorFunction(BankQueue& queue) 
{
    while (true) 
    {
        if (queue.getCount() > 0) 
        {
            queue.serveClient();
        }
        else if (queue.isClientsDone()) 
        {
            // Клиенты закончились и очередь пуста
            std::cout << "[Operator] Working day is over, leaving home!" << std::endl;
            break;
        }

        std::this_thread::sleep_for(std::chrono::seconds(2));
    }
}

int main(int argc, char** argv) 
{
   
    int max_clients, total_clients;

    std::cout << "Enter maximum clients in queue: ";
    std::cin >> max_clients;
    std::cout << "Enter entire amount of clients arriving: ";
    std::cin >> total_clients;

    if (max_clients <= 0 || total_clients <= 0) 
    {
        std::cout << "Positive numbers only!" << std::endl;
        return 1;
    }

    BankQueue queue(max_clients);

    std::cout << "\n=== Start simulation ===" << std::endl;
    std::cout << "Maximum in queue: " << max_clients << std::endl;
    std::cout << "Total amount of clients: " << total_clients << std::endl;
    std::cout << "Client arriving each 1 second" << std::endl;
    std::cout << "Operator working in 2 seconds\n" << std::endl;

    std::thread client(clientFunction, std::ref(queue), total_clients);
    std::thread operator_(operatorFunction, std::ref(queue));

    client.join();
    operator_.join();

    std::cout << "\n=== Simulation over ===" << std::endl;

    return EXIT_SUCCESS;
}