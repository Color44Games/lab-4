#pragma once

class Exception {
protected:
    const char* message;

public:
    explicit Exception(const char* msg) : message(msg) {}
    virtual ~Exception() = default;

    virtual const char* GetMessage() const {
        return message;
    }
};

class IndexOutOfRange : public Exception {
public:
    explicit IndexOutOfRange(const char* msg = "Index out of range") : Exception(msg) {}
};

class EmptyCollectionError : public Exception {
public:
    explicit EmptyCollectionError(const char* msg = "Empty collection") : Exception(msg) {}
};

class InvalidArgument : public Exception {
public:
    explicit InvalidArgument(const char* msg = "Invalid argument") : Exception(msg) {}
};

// Новые виды исключений для 4 лабороторной
class OrdinalError : public Exception {
public:
    explicit OrdinalError(const char* msg = "Negative ordinal") : Exception(msg) {}
};

class LazySequenceError : public Exception {
public:
    explicit LazySequenceError(const char* msg = "Lazy sequence error") : Exception(msg) {}
};

class StreamError : public Exception {
public:
    explicit StreamError(const char* msg = "Stream error") : Exception(msg) {}
};