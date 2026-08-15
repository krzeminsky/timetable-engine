#pragma once

#include <gtest/gtest.h>
#include <memory>
#include <timetable_engine/model.hpp>
#include <timetable_engine/output_generated.h>
#include <timetable_engine/payload_generated.h>

class ModelFixture : public ::testing::Test {
  protected:
	flatbuffers::DetachedBuffer payloadBuffer;
	const Payload *payloadPtr;

	std::unique_ptr<tt::Model> model;

	flatbuffers::DetachedBuffer outputBuffer;
	const Output *outputPtr;

	void SetUp() override;
};