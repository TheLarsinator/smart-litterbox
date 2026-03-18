#ifndef CATANALYZERSERVICE_H
#define CATANALYZERSERVICE_H

#include <Arduino.h>

struct CatAnalysisResult {
  bool isValid;
  float catWeight;
  float wasteWeight;
  float highestStableWeight;
};

class CatAnalyzerService {
private:
  // Configuration parameters (configurable)
  static const int MIN_STABILITY_SAMPLES = 3;
  static const int MAX_STABILITY_SAMPLES = 20;
  static const int DEFAULT_STABILITY_SAMPLES = 5;
  int stabilitySamples;  // Number of samples needed for stability
  float stabilityThreshold;  // Max difference in grams for stability
  float minWeightThreshold;  // Minimum weight in grams to consider
  
  // Weight tracking
  float lastWeight;  // Last measurement received
  float highestStableWeight;  // Highest stable weight detected
  
  // Stability detection
  float weightBuffer[MAX_STABILITY_SAMPLES];
  int bufferIndex;
  int bufferCount;
  
  // Helper methods
  bool isStable();
  float getBufferAverage();
  float getBufferRange();
  
public:
  // Constructor
  CatAnalyzerService();
  
  // Analyze a weight measurement
  void AnalyzeWeight(float weight);
  
  // Get the analysis result
  CatAnalysisResult GetResult();
  
  // Reset the analyzer for a new session
  void Reset();
  
  // Configuration getters/setters
  float getStabilityThreshold() { return stabilityThreshold; }
  void setStabilityThreshold(float threshold);

  int getStabilitySamples() { return stabilitySamples; }
  void setStabilitySamples(int samples);
  
  float getMinWeightThreshold() { return minWeightThreshold; }
  void setMinWeightThreshold(float threshold);
};

#endif
