#pragma once
#include <string>
#include <optional>
#include <iostream>
#include <hiredis/hiredis.h>

class RedisCache {
public:
    RedisCache() : ctx_(nullptr) {}
    ~RedisCache() { disconnect(); }

    bool connect(const std::string& host = "127.0.0.1", int port = 6379) {
        disconnect();
        ctx_ = redisConnect(host.c_str(), port);
        if (!ctx_ || ctx_->err) {
            if (ctx_) std::cerr << "Redis connect error: " << ctx_->errstr << "\n";
            return false;
        }
        return true;
    }

    void disconnect() {
        if (ctx_) { redisFree(ctx_); ctx_ = nullptr; }
    }

    bool set(const std::string& key, const std::string& val, int ttl_seconds = 60) {
        if (!ctx_) return false;
        redisReply* r = (redisReply*)redisCommand(ctx_, "SET %s %s EX %d", key.c_str(), val.c_str(), ttl_seconds);
        if (!r) return false;
        freeReplyObject(r);
        return true;
    }

    std::optional<std::string> get(const std::string& key) {
        if (!ctx_) return std::nullopt;
        redisReply* r = (redisReply*)redisCommand(ctx_, "GET %s", key.c_str());
        if (!r) return std::nullopt;
        std::optional<std::string> out;
        if (r->type == REDIS_REPLY_STRING) out = std::string(r->str, r->len);
        freeReplyObject(r);
        return out;
    }

private:
    redisContext* ctx_;
};
