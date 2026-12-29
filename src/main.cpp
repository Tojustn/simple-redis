#include "server.hpp"
#include <exception>
#include <iostream>
int main() { 
   try{
   Server server{6379}; 
   server.run();
   }
   catch(const std::exception& e ){
      std::cerr << e.what() << '\n';
      return 1;
   }
    return 0; }
