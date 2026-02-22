#pragma once

#include <optional>

#include <sys/stat.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
#include <span>
#include <unistd.h>

// file to mem (unix api)
struct MmapFile
{
    static std::optional<MmapFile> create(const char* fileName){
        int fd = open(fileName, O_RDONLY);
        if (fd < 0)
        {
            return std::nullopt;
        }

        struct stat stat{};
        if (fstat(fd, &stat) == -1) {
            ::close(fd);
            return std::nullopt;
        }

        const size_t length = stat.st_size;

        void* addr = mmap(NULL, length, PROT_READ, MAP_PRIVATE, fd, 0);
        if (addr == MAP_FAILED){
            ::close(fd);
            return std::nullopt;
        }

        // no effect !
        // madvise(addr, length, MADV_SEQUENTIAL | MADV_WILLNEED);

        return MmapFile(length, addr, fd);
    }

    ~MmapFile()
    {
        close();
    }

    std::span<const std::byte> getData() const
    {
        return  std::span<const std::byte>(static_cast<const std::byte*>(m_addr), m_length);
    }

    MmapFile(MmapFile&& mmapFile)
        :m_length(mmapFile.m_length), m_addr(mmapFile.m_addr), m_fd(mmapFile.m_fd)
    {
        mmapFile.m_length = 0u;
        mmapFile.m_addr = nullptr;
        mmapFile.m_fd = -1;
    }

    MmapFile& operator=(MmapFile&& mmapFile)
    {
        if (this != &mmapFile)
        {
            close();

            m_length = mmapFile.m_length;
            m_addr = mmapFile.m_addr;
            m_fd = mmapFile.m_fd;

            mmapFile.m_length = 0u;
            mmapFile.m_addr = nullptr;
            mmapFile.m_fd = -1;
        }

        return *this;
    }

private:

    void close()
    {
        if (m_addr != MAP_FAILED)
        {
            munmap(m_addr, m_length);
        }

        if (m_fd >= 0)
        {
            ::close(m_fd);
        }
    }

    MmapFile(size_t length, void* addr, int fd)
        :m_length(length), m_addr(addr), m_fd(fd)
    {
    }

    MmapFile(const MmapFile&) = delete;
    MmapFile& operator =(const MmapFile&) = delete;

    size_t m_length = 0zu;
    void* m_addr = nullptr;
    int m_fd = -1;
};
