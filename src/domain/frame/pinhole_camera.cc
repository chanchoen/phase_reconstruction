#include "domain/frame/pinhole_camera.h"

namespace phase::domain::frame {

bool PinholeCamera::IsValid() const {
  return width_ > 0 && height_ > 0 && fx_ > 0.0f && fy_ > 0.0f;
}

bool PinholeCamera::operator==(const PinholeCamera& other) const {
  return width_ == other.width_ && height_ == other.height_ && fx_ == other.fx_ &&
         fy_ == other.fy_ && cx_ == other.cx_ && cy_ == other.cy_ &&
         rotation_camera_from_world_ == other.rotation_camera_from_world_ &&
         translation_camera_from_world_ == other.translation_camera_from_world_;
}

int PinholeCamera::width() const {
  return width_;
}

void PinholeCamera::set_width(int width) {
  width_ = width;
}

int PinholeCamera::height() const {
  return height_;
}

void PinholeCamera::set_height(int height) {
  height_ = height;
}

float PinholeCamera::fx() const {
  return fx_;
}

void PinholeCamera::set_fx(float fx) {
  fx_ = fx;
}

float PinholeCamera::fy() const {
  return fy_;
}

void PinholeCamera::set_fy(float fy) {
  fy_ = fy;
}

float PinholeCamera::cx() const {
  return cx_;
}

void PinholeCamera::set_cx(float cx) {
  cx_ = cx;
}

float PinholeCamera::cy() const {
  return cy_;
}

void PinholeCamera::set_cy(float cy) {
  cy_ = cy;
}

const Eigen::Matrix3f& PinholeCamera::rotation_camera_from_world() const {
  return rotation_camera_from_world_;
}

Eigen::Matrix3f& PinholeCamera::rotation_camera_from_world() {
  return rotation_camera_from_world_;
}

const Eigen::Vector3f& PinholeCamera::translation_camera_from_world() const {
  return translation_camera_from_world_;
}

Eigen::Vector3f& PinholeCamera::translation_camera_from_world() {
  return translation_camera_from_world_;
}

Eigen::Vector3f PinholeCamera::CenterInWorld() const {
  return -(rotation_camera_from_world_.transpose() * translation_camera_from_world_);
}

}  // namespace phase::domain::frame
