#include <algorithm>
#include <utility>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>
#include <cstdio>
class TinyDB {
    struct Location { std::uint64_t offset; std::uint32_t size; };
    std::filesystem::path path_;
    std::unordered_map<std::string, Location> index_;
    static constexpr char MAGIC[8] = {'T','I','N','Y','D','B','0','1'};
    static void writeU32(std::ostream& out, std::uint32_t x) {
        for (int i=0; i<4; ++i) out.put(static_cast<char>((x >> (8*i)) & 255));
        if (!out) throw std::runtime_error("write failed");
    }
    static std::uint32_t readU32(std::istream& in) {
        std::uint32_t x=0;
        for (int i=0; i<4; ++i) {
            int b=in.get();
            if (b==EOF) throw std::runtime_error("truncated integer");
            x |= (static_cast<std::uint32_t>(b) << (8*i));
        }
        return x;
    }
    void appendRecord(const std::string& key, const std::string& value,
                      bool deleted) {
        if (key.empty()) throw std::invalid_argument("empty key");
        if (key.size() > 1000000 || value.size() > 64000000)
            throw std::length_error("record too large");
        std::ofstream out(path_, std::ios::binary | std::ios::app);
        if (!out) throw std::runtime_error("cannot open database for append");
        writeU32(out, static_cast<std::uint32_t>(key.size()));
        writeU32(out, static_cast<std::uint32_t>(value.size()));
        out.put(deleted ? 1 : 0);
        out.write(key.data(), static_cast<std::streamsize>(key.size()));
        auto valueOffset = static_cast<std::uint64_t>(out.tellp());
        out.write(value.data(), static_cast<std::streamsize>(value.size()));
        out.flush();
        if (!out) throw std::runtime_error("record write failed");
        // Close before updating in-memory index.
        out.close();
        if (!out) throw std::runtime_error("record close failed");
        if (deleted) index_.erase(key);
        else index_[key] = {valueOffset, static_cast<std::uint32_t>(value.size())};
    }
public:
    explicit TinyDB(std::string filename) : path_(std::move(filename)) {
        if (!std::filesystem::exists(path_) ||
            std::filesystem::file_size(path_) == 0) {
            std::ofstream out(path_, std::ios::binary);
            if (!out) throw std::runtime_error("cannot create database");
            out.write(MAGIC, sizeof(MAGIC));
        }
        std::ifstream in(path_, std::ios::binary);
        char magic[8]{};
        in.read(magic, sizeof(magic));
        if (in.gcount()!=8 || !std::equal(magic, magic+8, MAGIC))
            throw std::runtime_error("bad TinyDB header");
        rebuildIndex();
    }
    void rebuildIndex() {
        index_.clear();
        std::ifstream in(path_, std::ios::binary);
        in.seekg(8);
        while (in.peek()!=EOF) {
            auto keySize=readU32(in);
            auto valueSize=readU32(in);
            int deleted=in.get();
            if (deleted==EOF) throw std::runtime_error("truncated flag");
            if (keySize==0 || keySize>1000000 || valueSize>64000000 ||
                (deleted!=0 && deleted!=1) || (deleted && valueSize!=0))
                throw std::runtime_error("unreasonable record size");
            std::string key(keySize, '\0');
            in.read(key.data(), static_cast<std::streamsize>(keySize));
            auto valueOffset=static_cast<std::uint64_t>(in.tellg());
            auto fileSize = std::filesystem::file_size(path_);
            if (!in || valueOffset > fileSize || valueSize > fileSize - valueOffset)
                throw std::runtime_error("truncated record body");
            in.seekg(static_cast<std::streamoff>(valueSize), std::ios::cur);
            if (!in) throw std::runtime_error("truncated record body");
            if (deleted) index_.erase(key);
            else index_[key]={valueOffset,valueSize};
        }
    }
    void put(const std::string& key, const std::string& value) {
        appendRecord(key,value,false);
    }
    bool get(const std::string& key, std::string& result) const {
        auto it=index_.find(key);
        if (it==index_.end()) return false;
        std::ifstream in(path_,std::ios::binary);
        if (!in) throw std::runtime_error("cannot open database");
        in.seekg(static_cast<std::streamoff>(it->second.offset));
        result.assign(it->second.size,'\0');
        in.read(result.data(),static_cast<std::streamsize>(it->second.size));
        if (!in) throw std::runtime_error("value read failed");
        return true;
    }
    bool erase(const std::string& key) {
        if (index_.find(key)==index_.end()) return false;
        appendRecord(key,"",true);
        return true;
    }
    void printAll() const {
        for (const auto& pair:index_) {
            std::string value;
            if (get(pair.first,value))
                std::cout << pair.first << " => " << value << '\n';
        }
    }
    bool check() {
        auto old=index_;
        rebuildIndex();
        if (old.size()!=index_.size()) return false;
        for (const auto& p:old) {
            auto it=index_.find(p.first);
            if (it==index_.end() || it->second.offset!=p.second.offset ||
                it->second.size!=p.second.size) return false;
        }
        return true;
    }
    void compact() {
        auto temp=path_;
        temp += ".tmp";
        {
            std::ofstream out(temp,std::ios::binary|std::ios::trunc);
            if (!out) throw std::runtime_error("cannot create temp file");
            out.write(MAGIC,sizeof(MAGIC));
        }
        auto oldPath=path_;
        auto oldIndex=index_;
        path_=temp;
        index_.clear();
        try {
            for (const auto& pair:oldIndex) {
                std::ifstream in(oldPath,std::ios::binary);
                in.seekg(static_cast<std::streamoff>(pair.second.offset));
                std::string value(pair.second.size,'\0');
                in.read(value.data(),static_cast<std::streamsize>(pair.second.size));
                if (!in) throw std::runtime_error("compact read failed");
                appendRecord(pair.first,value,false);
            }
            path_=oldPath;
            auto backup=oldPath;
            backup += ".bak";
            std::error_code ec;
            std::filesystem::remove(backup,ec);
            std::filesystem::rename(oldPath,backup);
            try {
                std::filesystem::rename(temp,oldPath);
                std::filesystem::remove(backup,ec);
            } catch (...) {
                std::filesystem::rename(backup,oldPath,ec);
                throw;
            }
            rebuildIndex();
        } catch (...) {
            path_=oldPath;
            index_=oldIndex;
            std::filesystem::remove(temp);
            throw;
        }
    }
};
int main() {
    try {
        TinyDB db("students_cpp.tdb");
        db.put("student:101","Anna;Group=IT-31");
        db.put("student:102","Boris;Group=IT-31");
        db.put("student:101","Anna;Group=IT-32");
        std::string value;
        if (db.get("student:101",value))
            std::cout << "101 = " << value << '\n';
        std::cout << "All records:\n";
        db.printAll();
        std::cout << "Delete 102: " << db.erase("student:102") << '\n';
        std::cout << "Check: " << db.check() << '\n';
        db.compact();
        std::cout << "After compaction:\n";
        db.printAll();
    } catch (const std::exception& e) {
        std::cerr << "TinyDB error: " << e.what() << '\n';
        return 1;
    }
}
