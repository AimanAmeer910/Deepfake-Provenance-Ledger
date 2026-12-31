
#ifndef MERKLEDAG_H
#define MERKLEDAG_H

#include <string>
#include <map>
#include <vector>
#include <algorithm>
#include "MediaRecord.h"
#include "SHA256.h"

class MerkleDAG {
private:
    std::map<std::string, MediaRecord> records;
    std::map<std::string, std::string> nodeHashes;

    void addField(std::string& data, const std::string& field) const {
        data += std::to_string(field.size());
        data += ":";
        data += field;
    }

    std::string calculateNodeHash(
        const MediaRecord& record,
        const std::string& parentHash) const {

        std::string data;

        addField(data, record.getMediaId());
        addField(data, record.getCreator());
        addField(data, record.getMediaType());
        addField(data, record.getFileName());
        addField(data, record.getTimestamp());
        addField(data, record.getContentHash());
        addField(data, record.getParentId());
        addField(data, record.getEditDescription());
        addField(data, parentHash);

        return SHA256::hash(data);
    }

public:
    bool addRecord(const MediaRecord& record) {

        std::string id = record.getMediaId();
        std::string parent = record.getParentId();

        if (id.empty() || records.find(id) != records.end())
            return false;

        std::string parentHash = "";

        if (!parent.empty()) {
            auto it = nodeHashes.find(parent);

            if (it == nodeHashes.end())
                return false;

            parentHash = it->second;
        }

        std::string nodeHash =
            calculateNodeHash(record, parentHash);

        records.emplace(id, record);
        nodeHashes.emplace(id, nodeHash);

        return true;
    }

    bool searchRecord(const std::string& id) const {
        return records.find(id) != records.end();
    }

    const MediaRecord* getRecord(
        const std::string& id) const {

        auto it = records.find(id);

        if (it == records.end())
            return nullptr;

        return &it->second;
    }

    std::string getNodeHash(const std::string& id) const {
        auto it = nodeHashes.find(id);

        if (it == nodeHashes.end())
            return "";

        return it->second;
    }

    bool verifyRecord(const std::string& id) const {

        auto it = records.find(id);

        if (it == records.end())
            return false;

        const MediaRecord& record = it->second;
        std::string parentHash = "";

        if (!record.getParentId().empty()) {
            auto parent = nodeHashes.find(record.getParentId());

            if (parent == nodeHashes.end())
                return false;

            parentHash = parent->second;
        }

        std::string calculated =
            calculateNodeHash(record, parentHash);

        auto stored = nodeHashes.find(id);

        return stored != nodeHashes.end() &&
               stored->second == calculated;
    }

    bool verifyAll() const {

        for (const auto& item : records) {
            if (!verifyRecord(item.first))
                return false;
        }

        return true;
    }

    std::vector<MediaRecord> getHistory(
        const std::string& id) const {

        std::vector<MediaRecord> history;
        std::string current = id;

        while (!current.empty()) {

            auto it = records.find(current);

            if (it == records.end())
                break;

            history.push_back(it->second);
            current = it->second.getParentId();
        }

        std::reverse(history.begin(), history.end());

        return history;
    }

    const std::map<std::string, MediaRecord>&
    getAllRecords() const {
        return records;
    }

    size_t getTotalRecords() const {
        return records.size();
    }
};

#endif
