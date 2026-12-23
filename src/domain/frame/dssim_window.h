#ifndef DOMAIN_FRAME_DSSIM_WINDOW_H_
#define DOMAIN_FRAME_DSSIM_WINDOW_H_

#include <array>
#include <vector>

namespace phase::domain::frame {

class DssimWindow {
 public:
  static constexpr int kRadius_ = 5;
  static constexpr int kSize_ = 2 * kRadius_ + 1;

  bool IsValid() const;

  const std::array<double, kSize_>& weights() const;
  std::array<double, kSize_>& weights();
  void set_weights(const std::array<double, kSize_>& weights);
  const std::vector<double>& row_mass() const;
  std::vector<double>& row_mass();
  void set_row_mass(const std::vector<double>& row_mass);
  const std::vector<double>& column_mass() const;
  std::vector<double>& column_mass();
  void set_column_mass(const std::vector<double>& column_mass);

 private:
  std::array<double, kSize_> weights_{};
  std::vector<double> row_mass_;
  std::vector<double> column_mass_;
};

}  // namespace phase::domain::frame

#endif  // DOMAIN_FRAME_DSSIM_WINDOW_H_
