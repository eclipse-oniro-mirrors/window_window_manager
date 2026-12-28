/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/*
 * Host-side replacement for c_utils "refbase.h".
 * It implements the reference counting and the sptr / wptr behaviour that DMS relies on:
 * - A strong reference also holds a weak reference.
 * - An object is deleted when its last strong reference is released (OBJECT_LIFETIME_STRONG),
 *   even if weak references remain. A wptr then keeps only the counter block alive,
 *   so promote() fails without touching the deleted object.
 * - With OBJECT_LIFETIME_WEAK the object is deleted when its last weak reference is released.
 */

#ifndef DMS_HOST_TEST_STUBS_REFBASE_H
#define DMS_HOST_TEST_STUBS_REFBASE_H

#include <atomic>
#include <cstddef>
#include <memory>
#include <type_traits>
#include <utility>

namespace OHOS {

class RefBase;

class WeakRefType {
private:
    friend class RefBase;

    // The key of the constructor: only RefBase makes it, see RefBase::RefBase(). The constructor
    // takes the key and is public, so that std::make_shared, which constructs the counter block
    // from outside this class, can call it.
    struct Key {};

public:
    WeakRefType(Key) {}

    int32_t GetWeakRefCount() const
    {
        return weakRefs_.load(std::memory_order_relaxed);
    }

    int32_t GetStrongRefCount() const
    {
        return strongRefs_.load(std::memory_order_relaxed);
    }

    void IncWeak(const void*) const
    {
        weakRefs_.fetch_add(1, std::memory_order_relaxed);
    }

    void DecWeak(const void* id) const;

    bool AttemptIncWeak(const void*) const
    {
        int32_t expected = weakRefs_.load(std::memory_order_relaxed);
        while (expected > 0) {
            if (weakRefs_.compare_exchange_weak(expected, expected + 1, std::memory_order_acq_rel)) {
                return true;
            }
        }
        return false;
    }

    bool AttemptIncStrong(const void*) const
    {
        int32_t expected = strongRefs_.load(std::memory_order_acquire);
        while (expected > 0) {
            if (strongRefs_.compare_exchange_weak(expected, expected + 1, std::memory_order_acq_rel)) {
                weakRefs_.fetch_add(1, std::memory_order_relaxed);
                return true;
            }
        }
        return false;
    }

private:
    // Like the device implementation, the counters change inside const member functions.
    mutable std::atomic<int32_t> strongRefs_ { 0 };
    mutable std::atomic<int32_t> weakRefs_ { 0 }; // includes the weak references paired with strong references
    RefBase* owner_ = nullptr;
};

class RefBase {
public:
    enum {
        OBJECT_LIFETIME_STRONG = 0x0000,
        OBJECT_LIFETIME_WEAK = 0x0001,
        OBJECT_LIFETIME_MASK = 0x0000FFFF,
        OBJECT_LIFETIME_FOREVER = 0x0010,
    };

    RefBase() : refs_(std::make_shared<WeakRefType>(WeakRefType::Key {}))
    {
        refs_->owner_ = this;
    }

    // As on the device, copying does not copy the reference count.
    RefBase(const RefBase&) : RefBase()
    {
    }

    RefBase& operator=(const RefBase&)
    {
        return *this;
    }

    virtual ~RefBase()
    {
        // The counter block may outlive this object while wptr instances still hold it.
        refs_->owner_ = nullptr;
    }

    void IncStrong(const void* id) const
    {
        refs_->IncWeak(id);
        if (refs_->strongRefs_.fetch_add(1, std::memory_order_acq_rel) == 0) {
            const_cast<RefBase*>(this)->OnFirstStrongRef(id);
        }
    }

    // The device has these two names for the same operations.
    void IncStrongRef(const void* id) const
    {
        IncStrong(id);
    }

    void DecStrongRef(const void* id) const
    {
        DecStrong(id);
    }

    void DecStrong(const void* id) const
    {
        WeakRefType* refs = refs_.get();
        bool isLastStrong = refs->strongRefs_.fetch_sub(1, std::memory_order_acq_rel) == 1;
        refs->weakRefs_.fetch_sub(1, std::memory_order_acq_rel);
        if (!isLastStrong) {
            return;
        }
        auto* self = const_cast<RefBase*>(this);
        self->OnLastStrongRef(id);
        if ((self->lifetime_ & OBJECT_LIFETIME_MASK) == OBJECT_LIFETIME_STRONG) {
            delete self;
        }
    }

    void IncWeak(const void* id) const
    {
        refs_->IncWeak(id);
    }

    void DecWeak(const void* id) const
    {
        refs_->DecWeak(id);
    }

    void IncWeakRefct(const void* id) const
    {
        IncWeak(id);
    }

    void DecWeakRefct(const void* id) const
    {
        DecWeak(id);
    }

    bool AttemptIncStrong(const void* id) const
    {
        return refs_->AttemptIncStrong(id);
    }

    bool AttemptIncWeak(const void* id) const
    {
        return refs_->AttemptIncWeak(id);
    }

    int32_t GetSptrRefCount() const
    {
        return refs_->strongRefs_.load(std::memory_order_relaxed);
    }

    int32_t GetWptrRefCount() const
    {
        return refs_->weakRefs_.load(std::memory_order_relaxed);
    }

    int32_t GetStrongCount() const
    {
        return GetSptrRefCount();
    }

    int32_t GetWeakCount() const
    {
        return GetWptrRefCount() - GetSptrRefCount();
    }

    void ExtendObjectLifetime(int32_t method)
    {
        lifetime_ = static_cast<int32_t>(lifetime_ | method);
    }

    int32_t GetObjectLifetime() const
    {
        return lifetime_;
    }

    const std::shared_ptr<WeakRefType>& GetWeakRefs() const
    {
        return refs_;
    }

protected:
    virtual void OnFirstStrongRef(const void* id)
    {
        (void)id;
    }

    virtual void OnLastStrongRef(const void* id)
    {
        (void)id;
    }

    virtual void OnLastWeakRef(const void* id)
    {
        (void)id;
    }

private:
    friend class WeakRefType;

    int32_t lifetime_ = OBJECT_LIFETIME_STRONG;
    std::shared_ptr<WeakRefType> refs_;
};

inline void WeakRefType::DecWeak(const void* id) const
{
    if (weakRefs_.fetch_sub(1, std::memory_order_acq_rel) != 1) {
        return;
    }
    RefBase* object = owner_;
    if (object != nullptr && strongRefs_.load(std::memory_order_acquire) == 0 &&
        (object->lifetime_ & RefBase::OBJECT_LIFETIME_MASK) != RefBase::OBJECT_LIFETIME_STRONG) {
        object->OnLastWeakRef(id);
        delete object;
    }
}

template <typename T>
class sptr {
public:
    sptr() = default;

    sptr(T* other) : other_(other)
    {
        if (other_ != nullptr) {
            other_->IncStrong(this);
        }
    }

    sptr(const sptr<T>& other) : sptr(other.GetRefPtr())
    {
    }

    sptr(sptr<T>&& other) noexcept : other_(other.GetRefPtr())
    {
        other.other_ = nullptr;
    }

    template <typename O>
    sptr(const sptr<O>& other) : sptr(other.GetRefPtr())
    {
        static_assert(std::is_convertible_v<O*, T*>, "sptr<O> is not convertible to sptr<T>");
    }

    ~sptr()
    {
        if (other_ != nullptr) {
            other_->DecStrong(this);
        }
    }

    sptr<T>& operator=(T* other)
    {
        if (other != nullptr) {
            other->IncStrong(this);
        }
        T* previous = other_;
        other_ = other;
        if (previous != nullptr) {
            previous->DecStrong(this);
        }
        return *this;
    }

    sptr<T>& operator=(const sptr<T>& other)
    {
        return *this = other.GetRefPtr();
    }

    sptr<T>& operator=(sptr<T>&& other) noexcept
    {
        if (this != &other) {
            T* previous = other_;
            other_ = other.GetRefPtr();
            other.other_ = nullptr;
            if (previous != nullptr) {
                previous->DecStrong(this);
            }
        }
        return *this;
    }

    template <typename O>
    sptr<T>& operator=(const sptr<O>& other)
    {
        return *this = other.GetRefPtr();
    }

    T* GetRefPtr() const
    {
        return other_;
    }

    // Same as on the device: an sptr converts to its raw pointer implicitly.
    operator T*() const
    {
        return other_;
    }

    T& operator*() const
    {
        return *other_;
    }

    T* operator->() const
    {
        return other_;
    }

    explicit operator bool() const
    {
        return other_ != nullptr;
    }

    bool operator==(const sptr<T>& other) const
    {
        return other_ == other.GetRefPtr();
    }

    bool operator!=(const sptr<T>& other) const
    {
        return !(*this == other);
    }

    bool operator==(const T* other) const
    {
        return other_ == other;
    }

    bool operator!=(const T* other) const
    {
        return other_ != other;
    }

    bool operator<(const sptr<T>& other) const
    {
        return other_ < other.GetRefPtr();
    }

    template <typename O>
    sptr<O> CastTo() const
    {
        return sptr<O>(other_);
    }

    template <typename... Args>
    static sptr<T> MakeSptr(Args&&... args)
    {
        return sptr<T>(new T(std::forward<Args>(args)...));
    }

    // Takes over a reference that the caller already holds.
    void ForceSetRefPtr(T* other)
    {
        other_ = other;
    }

    void clear()
    {
        *this = nullptr;
    }

private:
    T* other_ = nullptr;
};

template <typename T>
class wptr {
public:
    wptr() = default;

    wptr(T* other) : ptr_(other), refs_(other != nullptr ? other->GetWeakRefs() : nullptr)
    {
        if (refs_ != nullptr) {
            refs_->IncWeak(this);
        }
    }

    wptr(const wptr<T>& other) : ptr_(other.GetRefPtr()), refs_(other.refs_)
    {
        if (refs_ != nullptr) {
            refs_->IncWeak(this);
        }
    }

    wptr(wptr<T>&& other) noexcept : ptr_(other.GetRefPtr()), refs_(std::move(other.refs_))
    {
        other.ptr_ = nullptr;
    }

    wptr(const sptr<T>& other) : wptr(other.GetRefPtr())
    {
    }

    ~wptr()
    {
        if (refs_ != nullptr) {
            refs_->DecWeak(this);
        }
    }

    wptr<T>& operator=(T* other)
    {
        if (other != ptr_) {
            wptr<T>(other).Swap(*this);
        }
        return *this;
    }

    wptr<T>& operator=(const wptr<T>& other)
    {
        if (this != &other) {
            wptr<T>(other).Swap(*this);
        }
        return *this;
    }

    wptr<T>& operator=(wptr<T>&& other) noexcept
    {
        if (this != &other) {
            wptr<T>(std::move(other)).Swap(*this);
        }
        return *this;
    }

    wptr<T>& operator=(const sptr<T>& other)
    {
        return *this = other.GetRefPtr();
    }

    T* GetRefPtr() const
    {
        return ptr_;
    }

    sptr<T> promote() const
    {
        sptr<T> result;
        if (refs_ != nullptr && refs_->AttemptIncStrong(this)) {
            result.ForceSetRefPtr(ptr_);
        }
        return result;
    }

    explicit operator bool() const
    {
        return ptr_ != nullptr;
    }

    bool operator==(const wptr<T>& other) const
    {
        return ptr_ == other.GetRefPtr();
    }

    bool operator!=(const wptr<T>& other) const
    {
        return !(*this == other);
    }

private:
    void Swap(wptr<T>& other)
    {
        std::swap(ptr_, other.ptr_);
        std::swap(refs_, other.refs_);
    }

    T* ptr_ = nullptr;
    std::shared_ptr<WeakRefType> refs_;
};

} // namespace OHOS
#endif // DMS_HOST_TEST_STUBS_REFBASE_H
