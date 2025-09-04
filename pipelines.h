// pipeline.h
#ifndef PIPELINE_H
#define PIPELINE_H

#include <vector>
#include <string>

// Represents a full pipeline: cmd1 | cmd2 | cmd3 ...
struct Pipeline {
    std::vector<std::vector<std::string>> commands;  // Each command's args
    std::string inputFile;       // Input file (if <)
    std::string outputFile;      // Output file (if > or >>)
    bool appendOutput = false;
    bool isBackground = false;
};

// Parse command line into a pipeline
bool parsePipeline( std::vector<std::string>& args, Pipeline& pipeline);

// Execute the pipeline
void executePipeline(const Pipeline& pipeline);

#endif