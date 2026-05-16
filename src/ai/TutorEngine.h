#pragma once

#include "ai/LocalLLMClient.h"
#include "core/Problem.h"
#include "execution/CodeRunner.h"

#include <QObject>
#include <functional>

class TutorEngine : public QObject {
    Q_OBJECT

public:
    explicit TutorEngine(QObject* parent = nullptr);

    void setLLMSettings(const LLMSettings& settings);
    void warmup();
    QString initialMessage(const Problem& problem, const QString& mode) const;
    QString requestHint(const Problem& problem, const QString& mode, int hintLevel);
    QString chat(const Problem& problem,
                 const QString& mode,
                 int hintLevel,
                 const QString& code,
                 const QString& userMessage);
    void chatStream(const Problem& problem,
                    const QString& mode,
                    int hintLevel,
                    const QString& code,
                    const QString& userMessage,
                    const std::function<void(const QString&)>& onPartial,
                    const std::function<void(const QString&)>& onFinished);
    QString feedback(const Problem& problem,
                     const QString& mode,
                     const QString& language,
                     const QString& code,
                     const ExecutionResult& result,
                     const QString& userTimeComplexity,
                     const QString& userSpaceComplexity);
    void feedbackStream(const Problem& problem,
                        const QString& mode,
                        const QString& language,
                        const QString& code,
                        const ExecutionResult& result,
                        const QString& userTimeComplexity,
                        const QString& userSpaceComplexity,
                        const std::function<void(const QString&)>& onPartial,
                        const std::function<void(const QString&)>& onFinished);

private:
    QString fallbackChat(const Problem& problem, const QString& mode, int hintLevel, const QString& userMessage) const;
    static QString fallbackFeedback(const Problem& problem,
                                    const ExecutionResult& result,
                                    const QString& userTimeComplexity,
                                    const QString& userSpaceComplexity);
    static QString summarizeResult(const ExecutionResult& result);

    LocalLLMClient client_;
};
