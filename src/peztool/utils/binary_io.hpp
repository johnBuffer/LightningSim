#pragma once

#include <fstream>

namespace pez
{
struct BinaryWriter
{
    std::ofstream outfile;

    explicit
    BinaryWriter(const std::filesystem::path& filepath)
        : outfile{filepath, std::istream::out | std::ios::binary}
    {}

    ~BinaryWriter()
    {
        if (outfile)
        {
            outfile.close();
        }
    }

    /** Dumps the provided value as a binary blob
     *
     * @tparam TValue The value's type
     * @param value The value to dump
     */
    template<typename TValue>
    void write(TValue const& value)
    {
        outfile.write(reinterpret_cast<const char*>(&value), sizeof(value));
    }

    /** Writes the provided value as a binary blob
     *
     * @param str The string to write
     */
    void writeString(std::string const& str)
    {
        outfile.write(str.data(), static_cast<int32_t>(str.size()));
    }
};

struct BinaryReader
{
    std::ifstream infile;

    explicit
    BinaryReader(std::filesystem::path const& filepath)
        : infile{filepath, std::ios_base::binary}
    {}

    ~BinaryReader()
    {
        if (infile)
        {
            infile.close();
        }
    }

    [[nodiscard]]
    bool isValid() const
    {
        return infile.operator bool();
    }

    template<typename TValue>
    TValue read()
    {
        TValue result = {};
        infile.read(reinterpret_cast<char*>(&result), sizeof(TValue));
        return result;
    }

    template<typename TValue>
    void readInto(TValue& value)
    {
        infile.read(reinterpret_cast<char*>(&value), sizeof(TValue));
    }

    std::string readString(int32_t const count)
    {
        std::string buffer(count, '\0');
        infile.read(&buffer[0], count);
        buffer.resize(infile.gcount());
        return buffer;
    }

    bool matchString(std::string const& str)
    {
        return readString(static_cast<int32_t>(str.size())) == str;
    }

    void reset()
    {
        infile.clear();
        infile.seekg(0, std::ios::beg);
    }
};
}