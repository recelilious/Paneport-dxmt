// Changed for Paneport on 2027-01-01: a buffer that is renamed very often takes its memory from
// pages, and the immediate context writes nothing into the memory of a command list.
#include "dxmt_dynamic.hpp"
#include "dxmt_texture.hpp"
#include <algorithm>

namespace dxmt {

/* A buffer takes pages only after its single allocations have filled about one page, and no fewer
   than 16 of them. A game can have thousands of constant buffers that it writes a few times in a
   frame, and each command list takes an allocation of its own. Pages for all of them would take
   many times the memory. */
static uint32_t
singleAllocationsBeforePages(uint64_t length) {
  // a single allocation has at least 256 bytes
  return std::max<uint32_t>(DXMT_PAGE_SIZE / std::max<uint64_t>(length, 256), 16);
}

DynamicBuffer::DynamicBuffer(Buffer *buffer, Flags<BufferAllocationFlag> flags, bool may_share_pages) :
    buffer(buffer),
    flags_(flags),
    name_(buffer->current()),
    may_share_pages_(may_share_pages),
    single_allocations_left_(singleAllocationsBeforePages(buffer->length())) {}

void
DynamicBuffer::incRef() {
  refcount_.fetch_add(1u, std::memory_order_acquire);
};

void
DynamicBuffer::decRef() {
  if (refcount_.fetch_sub(1u, std::memory_order_release) == 1u)
    delete this;
};

Rc<BufferAllocation>
DynamicBuffer::allocate(uint64_t coherent_seq_id) {
  std::lock_guard<dxmt::mutex> lock(mutex_);
  const bool share_pages = may_share_pages_ && !single_allocations_left_;
  Rc<BufferAllocation> ret;
  while (!fifo.empty() && fifo.front().will_free_at <= coherent_seq_id) {
    ret = std::move(fifo.front().allocation);
    fifo.pop();
    if (!share_pages || ret->hasSuballocatoin(1))
      return ret;
    ret = nullptr; // pages take the place of the single ones, which nothing uses any more
  }
  auto flags = flags_;
  if (share_pages)
    flags.set(BufferAllocationFlag::SuballocateFromOnePage);
  else if (single_allocations_left_)
    single_allocations_left_--;
  return buffer->allocate(flags);
}

void
DynamicBuffer::updateImmediateName(uint64_t current_seq_id, Rc<BufferAllocation> &&allocation, uint32_t suballocation, bool owned_by_command_list) {
  std::lock_guard<dxmt::mutex> lock(mutex_);
  if (!owned_by_command_list_)
    fifo.push(QueueEntry{.allocation = std::move(name_), .will_free_at = current_seq_id});
  name_ = std::move(allocation);
  name_suballocation_ = suballocation;
  owned_by_command_list_ = owned_by_command_list;
}

void
DynamicBuffer::recycle(uint64_t current_seq_id, Rc<BufferAllocation> &&allocation) {
  std::lock_guard<dxmt::mutex> lock(mutex_);
  if (owned_by_command_list_) {
    if (name_.ptr() == allocation.ptr()) {
      owned_by_command_list_ = false;
      auto _ = std::move(allocation);
      return;
    }
  }
  fifo.push(QueueEntry{.allocation = std::move(allocation), .will_free_at = current_seq_id});
}

uint32_t
DynamicBuffer::nextSuballocation() {
  /* A command list can run again, and then the parts behind its last one would be given out a
     second time while the GPU still reads them. Each Map comes here, so it takes no lock: only the
     immediate context changes the name, and a list that gives the name back meanwhile is seen at
     the next call. */
  if (owned_by_command_list_.load(std::memory_order_acquire))
    return 0;
  if (name_->hasSuballocatoin(name_suballocation_ + 1)) {
    return ++name_suballocation_;
  }
  return 0;
}

DynamicLinearTexture::DynamicLinearTexture(Texture *texture, Flags<TextureAllocationFlag> flags) :
    texture(texture),
    flags_(flags),
    name_(texture->current()) {}

void
DynamicLinearTexture::incRef() {
  refcount_.fetch_add(1u, std::memory_order_acquire);
};

void
DynamicLinearTexture::decRef() {
  if (refcount_.fetch_sub(1u, std::memory_order_release) == 1u)
    delete this;
};

Rc<TextureAllocation>
DynamicLinearTexture::allocate(uint64_t coherent_seq_id) {
  std::lock_guard<dxmt::mutex> lock(mutex_);
  Rc<TextureAllocation> ret;
  for (;;) {
    if (fifo.empty()) {
      break;
    }
    auto entry = fifo.front();
    if (entry.will_free_at > coherent_seq_id) {
      break;
    }
    ret = std::move(entry.allocation);
    fifo.pop();
    break;
  }
  if (!ret.ptr())
    ret = texture->allocate(flags_);
  return ret;
}

void
DynamicLinearTexture::updateImmediateName(uint64_t current_seq_id, Rc<TextureAllocation> &&allocation, bool owned_by_command_list) {
  std::lock_guard<dxmt::mutex> lock(mutex_);
  if (!owned_by_command_list_)
    fifo.push(QueueEntry{.allocation = std::move(name_), .will_free_at = current_seq_id});
  name_ = std::move(allocation);
  owned_by_command_list_ = owned_by_command_list;
}

void
DynamicLinearTexture::recycle(uint64_t current_seq_id, Rc<TextureAllocation> &&allocation) {
  std::lock_guard<dxmt::mutex> lock(mutex_);
  if (owned_by_command_list_) {
    if (name_.ptr() == allocation.ptr()) {
      owned_by_command_list_ = false;
      auto _ = std::move(allocation);
      return;
    }
  }
  fifo.push(QueueEntry{.allocation = std::move(allocation), .will_free_at = current_seq_id});
}

} // namespace dxmt
