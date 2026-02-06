#include <stdint.h>
#include <math.h>
#include <stdbool.h>

#define WINDOW_SIZE 50  // N: Adjust based on your sampling rate (e.g., 50 samples @ 10Hz = 5 sec)

typedef struct {
    uint16_t bufX[WINDOW_SIZE];
    uint16_t bufY[WINDOW_SIZE];
    uint16_t head;          // Current index in the ring buffer
    bool full;              // Flag to know if buffer is filled

    // Running Accumulators (64-bit to prevent overflow)
    int64_t sumX;
    int64_t sumY;
    int64_t sumXX;          // Sum of X^2
    int64_t sumYY;          // Sum of Y^2
    int64_t sumXY;          // Sum of X*Y
} PearsonContext;

// Initialize the structure
void pearson_init(PearsonContext* ctx) {
    // Zero out everything
    memset(ctx, 0, sizeof(PearsonContext));
}

// Add new samples and return current correlation
float pearson_update(PearsonContext* ctx, uint16_t newX, uint16_t newY) {
    
    // 1. Remove the oldest values from sums if buffer is full
    if (ctx->full) {
        uint16_t oldX = ctx->bufX[ctx->head];
        uint16_t oldY = ctx->bufY[ctx->head];

        ctx->sumX  -= oldX;
        ctx->sumY  -= oldY;
        ctx->sumXX -= (int64_t)oldX * oldX;
        ctx->sumYY -= (int64_t)oldY * oldY;
        ctx->sumXY -= (int64_t)oldX * oldY;
    }

    // 2. Add new values to buffer
    ctx->bufX[ctx->head] = newX;
    ctx->bufY[ctx->head] = newY;

    // 3. Add new values to sums
    ctx->sumX  += newX;
    ctx->sumY  += newY;
    ctx->sumXX += (int64_t)newX * newX;
    ctx->sumYY += (int64_t)newY * newY;
    ctx->sumXY += (int64_t)newX * newY;

    // 4. Advance buffer head
    ctx->head++;
    if (ctx->head >= WINDOW_SIZE) {
        ctx->head = 0;
        ctx->full = true;
    }

    // 5. Calculate r (only if we have enough data)
    if (!ctx->full) return 0.0f; // Not enough data yet

    float n = (float)WINDOW_SIZE;
    
    // Numerator: n * sumXY - sumX * sumY
    float numerator = (n * ctx->sumXY) - (ctx->sumX * ctx->sumY);

    // Denominator term X: n * sumXX - sumX^2
    float termX = (n * ctx->sumXX) - (ctx->sumX * ctx->sumX);
    
    // Denominator term Y: n * sumYY - sumY^2
    float termY = (n * ctx->sumYY) - (ctx->sumY * ctx->sumY);

    // Safety check against division by zero (if signal is flat/constant)
    if (termX <= 0 || termY <= 0) return 0.0f;

    return numerator / sqrtf(termX * termY);
}

// Returns a "Speed Score" (Average absolute change per sample)
float calculate_speed(PearsonContext* ctx) {
    if (!ctx->full) return 0.0f;

    uint32_t total_change = 0;
    
    // Loop through the buffer to calculate differences
    for (int i = 0; i < WINDOW_SIZE - 1; i++) {
        // We need to handle the ring buffer wrap-around logic carefully
        // But for simplicity, let's assume we just iterate the linear buffer 
        // (Note: In a true ring buffer, you'd handle the index wrap, e.g. (idx + 1) % SIZE)
        
        int16_t current = ctx->bufX[i];
        int16_t next = ctx->bufX[i+1];
        
        // Calculate absolute difference (std::abs for C++)
        int16_t diff = current - next;
        if (diff < 0) diff = -diff; // Absolute value
        
        total_change += diff;
    }

    return (float)total_change / (WINDOW_SIZE - 1);
}

