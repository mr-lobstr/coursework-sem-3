import "../panels-styles/studentTestStatus.css";

export default function StudentTestStatusPanel({
    test,
    attemptsInfo,
    result,
    onStart
}) {
    if (!test || !attemptsInfo) return null;

    const now = new Date();
    const availableFrom = new Date(test.available_from.replace(" ", "T"));
    const availableUntil = new Date(test.available_until.replace(" ", "T"));

    const attempts = attemptsInfo[0].attempts_cnt;
    const attemptsLimit = test.attempts_limit;
    const attemptsLeft = attemptsLimit - attempts;

    const timeIsOut = now > availableUntil;
    const availableNow = now >= availableFrom && now <= availableUntil;

    /* доступен → кнопка */
    const testAvailable =
        availableNow &&
        attempts < attemptsLimit;

    /* время вышло и ни одной попытки */
    const noAttemptsAndTimeOut =
        timeIsOut && attempts === 0;

    /* показывать кнопку (только если можно начать) */
    const showStartButton = testAvailable;

    return (
        <div className="sts-row">

            {/* ПАНЕЛЬ №1 — РЕЗУЛЬТАТ */}
            <div className="sts-panel sts-white">
                <div className="sts-title-main">Текущий результат</div>

                {attempts === 0 ? (
                    <div className="sts-result">
                        <div>Результата нет</div>
                    </div>
                ) : (
                    <div className="sts-result">
                        <div><b>Первичные баллы:</b> {result.points} / {result.max_points}</div>
                        <div><b>Процент:</b> {Math.round(result.percentage)}%</div>
                    </div>
                )}

                {noAttemptsAndTimeOut && (
                    <div className="sts-sub">Время теста истекло</div>
                )}
            </div>

            {/* ПАНЕЛЬ №2 — КНОПКА (СПРАВА) */}
            {showStartButton && (
                <div
                    className="sts-panel sts-green sts-button"
                    onClick={onStart}
                    style={{ cursor: "pointer" }}
                >
                    <div className="sts-title"><b>Приступить к выполнению</b></div>
                    {attemptsLimit > 0 && (
                        <div className="sts-sub">Осталось попыток: {attemptsLeft}</div>
                    )}
                </div>
            )}

        </div>
    );
}
