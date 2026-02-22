#pragma once

#include <system_error>
#include <iostream>

namespace DataTransfer
{
    struct Error
    {
        enum class Type {System, Timeout, Unknown};

        static Error createTimeout(){
            return {.type = Type::Timeout};
        }

        static Error createError(std::error_code error = {errno, std::generic_category()}){
            return {.type = Type::System, .systemCode = error};
        }

        Type type = Type::Unknown;
        std::error_code systemCode = {};
    };

    namespace Helpers
    {
        inline void printError(DataTransfer::Error error)
        {
            switch(error.type)
            {
                case DataTransfer::Error::Type::System:
                    std::cout << "Socket error [" << error.systemCode.value() << "]: " << error.systemCode.message() << std::endl;
                    break;
                case DataTransfer::Error::Type::Timeout:
                    std::cout << "Socket timeout error" << std::endl;
                    break;
                case DataTransfer::Error::Type::Unknown:
                    std::cout << "Socket unknown error" << std::endl;
                    break;
            }
        }
    }
}
