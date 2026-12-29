#pragma once

class UniqueFd {
public:
  explicit UniqueFd(int fd = -1) noexcept;

  ~UniqueFd();

  UniqueFd(const UniqueFd &) = delete;
  UniqueFd &operator=(const UniqueFd &) = delete;

  UniqueFd(UniqueFd &&other) noexcept;

  UniqueFd &operator=(UniqueFd &&other) noexcept;

  int get() const noexcept;
  bool valid() const noexcept;

  void reset(int new_fd = -1) noexcept;

private:
  int fd_ = -1;
};
