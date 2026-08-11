#pragma once

#include <gtest/gtest.h>
#include <memory>
#include <timetable_engine/model.hpp>

class ModelFixture : public ::testing::Test {
  protected:
	flatbuffers::DetachedBuffer payloadBuffer;
	std::unique_ptr<tt::Model> model;

	void SetUp() override;
};