
#ifndef MEDIARECORD_H
#define MEDIARECORD_H

#include <string>

class MediaRecord {
private:
    std::string mediaId;
    std::string creator;
    std::string mediaType;
    std::string fileName;
    std::string timestamp;
    std::string contentHash;
    std::string parentId;
    std::string editDescription;

public:
    MediaRecord() = default;

    MediaRecord(std::string id, std::string cr,
                std::string type, std::string file,
                std::string time, std::string hash,
                std::string parent, std::string description)
        : mediaId(id), creator(cr), mediaType(type),
          fileName(file), timestamp(time),
          contentHash(hash), parentId(parent),
          editDescription(description) {}

    std::string getMediaId() const { return mediaId; }
    std::string getCreator() const { return creator; }
    std::string getMediaType() const { return mediaType; }
    std::string getFileName() const { return fileName; }
    std::string getTimestamp() const { return timestamp; }
    std::string getContentHash() const { return contentHash; }
    std::string getParentId() const { return parentId; }
    std::string getEditDescription() const { return editDescription; }
};

#endif
