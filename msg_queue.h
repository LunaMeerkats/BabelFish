#ifndef MSG_QUEUE_H
#define MSG_QUEUE_H


#include <string.h>   // For memcpy

// Fixed-size, non-blocking FIFO queue suitable for embedded systems
template <typename T, size_t Capacity>
class MsgQueue {
public:
    MsgQueue() : head_(0), tail_(0), size_(0) {}

    // Enqueue an element. Returns true on success, false if the queue is full.
    bool push(const T& item) {
        if (isFull()) {
            return false; // Queue is full
        }
        buffer_[tail_] = item;
        tail_ = (tail_ + 1) % Capacity;
        size_++;
        return true;
    }

    // Dequeue an element. Returns true on success and assigns the popped item to 'item'.
    // Returns false if the queue is empty.
    bool pop(T& item) {
        if (isEmpty()) {
            return false; // Queue is empty
        }
        item = buffer_[head_];
        head_ = (head_ + 1) % Capacity;
        size_--;
        return true;
    }

    // Get current size
    size_t size() const {
        return size_;
    }

    // Check if the queue is empty
    bool isEmpty() const {
        return size_ == 0;
    }

    // Check if the queue is full
    bool isFull() const {
        return size_ == Capacity;
    }

private:
    T buffer_[Capacity];
    size_t head_;
    size_t tail_;
    size_t size_;
};

#endif // MSG_QUEUE_H
