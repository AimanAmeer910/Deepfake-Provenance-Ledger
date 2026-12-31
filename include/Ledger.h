
#ifndef LEDGER_H
#define LEDGER_H

#include <string>
#include <vector>
#include "BloomFilter.h"
#include "MerkleDAG.h"
#include "MediaRecord.h"

class Ledger {
private:
    BloomFilter bloom;
    MerkleDAG dag;

public:

    bool registerMedia(const MediaRecord& record) {

        const std::string& hash = record.getContentHash();

        if (dag.searchRecord(record.getMediaId()))
            return false;

        if (fingerprintExists(hash))
            return false;

        if (!dag.addRecord(record))
            return false;

        bloom.insert(hash);

        return true;
    }

    bool verifyMedia(
        const std::string& id,
        const std::string& fingerprint) const {

        const MediaRecord* record = dag.getRecord(id);

        return record != nullptr &&
               record->getContentHash() == fingerprint &&
               dag.verifyRecord(id);
    }

    bool verifyAllRecords() const {
        return dag.verifyAll();
    }

    bool searchMedia(const std::string& id) const {
        return dag.searchRecord(id);
    }

    int totalRecords() const {
        return static_cast<int>(dag.getTotalRecords());
    }

    std::vector<MediaRecord> viewHistory(
        const std::string& id) const {

        return dag.getHistory(id);
    }

    std::vector<MediaRecord> getAllRecords() const {

        std::vector<MediaRecord> result;

        for (const auto& item : dag.getAllRecords()) {
            result.push_back(item.second);
        }

        return result;
    }

    bool fingerprintExists(const std::string& hash) const {

        if (!bloom.possiblyContains(hash))
            return false;

        for (const auto& item : dag.getAllRecords()) {

            if (item.second.getContentHash() == hash)
                return true;
        }

        return false;
    }

    std::string getNodeHash(const std::string& id) const {
        return dag.getNodeHash(id);
    }
};

#endif
