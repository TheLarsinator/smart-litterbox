#include "CatAnalyzerService.h"

CatAnalyzerService::CatAnalyzerService() {
  // Set default parameter values
  stabilitySamples = DEFAULT_STABILITY_SAMPLES;
  stabilityThreshold = 25.0;
  minWeightThreshold = 1500.0;
  
  Reset();
}

void CatAnalyzerService::AnalyzeWeight(float weight) {
  // Store the last measurement
  lastWeight = weight;
  
  // Add weight to circular buffer
  weightBuffer[bufferIndex] = weight;
  bufferIndex = (bufferIndex + 1) % stabilitySamples;
  if (bufferCount < stabilitySamples) {
    bufferCount++;
  }
  
  // Check if we have enough samples and if they're stable
  if (bufferCount == stabilitySamples && isStable()) {
    float avgWeight = getBufferAverage();
    
    // Update highest stable weight if this is higher
    if (avgWeight > highestStableWeight) {
      highestStableWeight = avgWeight;
      Serial.print("CatAnalyzer: New highest stable weight: ");
      Serial.print(highestStableWeight);
      Serial.println(" g");
    }
  }
}

bool CatAnalyzerService::isStable() {
  // Check if all samples are above the minimum threshold
  for (int i = 0; i < stabilitySamples; i++) {
    if (weightBuffer[i] < minWeightThreshold) {
      return false;
    }
  }
  
  // Check if the range of samples is within the stability threshold
  float range = getBufferRange();
  return (range < stabilityThreshold);
}

float CatAnalyzerService::getBufferAverage() {
  float sum = 0.0;
  for (int i = 0; i < bufferCount; i++) {
    sum += weightBuffer[i];
  }
  return sum / bufferCount;
}

float CatAnalyzerService::getBufferRange() {
  float minVal = weightBuffer[0];
  float maxVal = weightBuffer[0];
  
  for (int i = 1; i < bufferCount; i++) {
    if (weightBuffer[i] < minVal) minVal = weightBuffer[i];
    if (weightBuffer[i] > maxVal) maxVal = weightBuffer[i];
  }
  
  return maxVal - minVal;
}

CatAnalysisResult CatAnalyzerService::GetResult() {
  CatAnalysisResult result;

  result.highestStableWeight = highestStableWeight;
  
  // Check if we detected a valid stable weight above threshold
  result.isValid = (highestStableWeight >= minWeightThreshold);
  
  // Waste weight is the last measurement
  result.wasteWeight = lastWeight;
  
  // Cat weight is highest stable weight minus waste weight
  result.catWeight = highestStableWeight - result.wasteWeight;
  
  // Ensure cat weight is not negative and above the threshold.
  if (result.catWeight < 0 || result.catWeight < minWeightThreshold) {
    result.catWeight = 0;
    result.isValid = false;
  }
  
  if (!result.isValid) {
    Serial.println("CatAnalyzer: Invalid result - no stable weight detected above threshold");
    return result;
  }
  
  Serial.println("CatAnalyzer: Analysis result:");
  Serial.print("  Highest stable weight: ");
  Serial.print(highestStableWeight);
  Serial.println(" g");
  Serial.print("  Waste weight: ");
  Serial.print(result.wasteWeight);
  Serial.println(" g");
  Serial.print("  Cat weight: ");
  Serial.print(result.catWeight);
  Serial.println(" g");
  
  return result;
}

void CatAnalyzerService::Reset() {
  lastWeight = 0.0;
  highestStableWeight = 0.0;
  bufferIndex = 0;
  bufferCount = 0;
  
  // Clear the buffer
  for (int i = 0; i < MAX_STABILITY_SAMPLES; i++) {
    weightBuffer[i] = 0.0;
  }
  
  Serial.println("CatAnalyzer: Reset complete");
}

void CatAnalyzerService::setStabilityThreshold(float threshold) {
  stabilityThreshold = threshold;
  Serial.print("CatAnalyzer: Stability threshold set to ");
  Serial.print(stabilityThreshold);
  Serial.println(" g");
}

void CatAnalyzerService::setStabilitySamples(int samples) {
  int constrainedSamples = constrain(samples, MIN_STABILITY_SAMPLES, MAX_STABILITY_SAMPLES);
  
  if (stabilitySamples == constrainedSamples) {
    return;
  }
  
  stabilitySamples = constrainedSamples;
  Reset();
  
  Serial.print("CatAnalyzer: Stability samples set to ");
  Serial.println(stabilitySamples);
}

void CatAnalyzerService::setMinWeightThreshold(float threshold) {
  minWeightThreshold = threshold;
  Serial.print("CatAnalyzer: Min weight threshold set to ");
  Serial.print(minWeightThreshold);
  Serial.println(" g");
}
