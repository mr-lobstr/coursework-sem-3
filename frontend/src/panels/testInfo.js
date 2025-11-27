import { useState } from 'react';
import {
    CalendarDays,
    Clock,
    Trophy,
    Eye,
    Repeat,
    BadgeCheck
} from 'lucide-react';

import TeacherViewPanel from './teacherView';
import '../panels-styles/testInfo.css';

export default function TestInfo({ test, author, course }) {
    const [selectedAuthor, setSelectedAuthor] = useState(null);

    if (!test) return null;

    const formatDate = (str) => {
        const d = new Date(str);
        return d.toLocaleString('ru-RU', {
            day: '2-digit',
            month: 'long',
            year: 'numeric',
            hour: '2-digit',
            minute: '2-digit'
        });
    };

    const getMinuteWord = (n) => {
        if (n % 10 === 1 && n % 100 !== 11) return 'минута';
        if ([2, 3, 4].includes(n % 10) && ![12, 13, 14].includes(n % 100)) return 'минуты';
        return 'минут';
    };

    const now = new Date();
    const available =
        now >= new Date(test.available_from) &&
        now <= new Date(test.available_until);

    const viewModeText = {
        only_points: 'Только баллы',
        incorrect_answers: 'Ошибки',
        with_details: 'Подробно'
    }[test.result_view_mode] || '—';

    const resultMethodText =
        test.resulting_attempt === 'last' ? 'Последний' : 'Лучший';

    return (
        <div className="test-info-wrapper">

            {/* Автор и курс */}
            <div className="test-auth-course-line">

                {author && (
                    <div
                        className="test-author-block"
                        onClick={() => setSelectedAuthor(author)}
                    >
                        <div className="ac-title">
                            {author.surname} {author.name} {author.middle_name}
                        </div>
                        <div className="ac-subtitle">Автор теста</div>
                    </div>
                )}

                {course && (
                    <div className="test-course-block">
                        <div className="ac-title">{course.name}</div>
                        <div className="ac-subtitle">Курс</div>
                    </div>
                )}

            </div>


            {/* Основная сетка */}
            <div className="test-info-grid">

                {/* Левая колонка: метрики */}
                <div className="test-info-column">

                    {/* Ряд 1 */}
                    <div className="info-row">

                        <div className="info-card small">
                            <Trophy size={18} className="info-icon green" />
                            <div className="info-text">
                                <div className="info-value">{test.max_points}</div>
                                <div className="info-label">Максимум</div>
                            </div>
                        </div>

                        <div className="info-card small">
                            <Clock size={18} className="info-icon blue" />
                            <div className="info-text">
                                <div className="info-value">
                                    {test.duration_limit} {getMinuteWord(test.duration_limit)}
                                </div>
                                <div className="info-label">Время</div>
                            </div>
                        </div>

                        <div className="info-card small">
                            <Repeat size={18} className="info-icon green" />
                            <div className="info-text">
                                <div className="info-value">{test.attempts_limit}</div>
                                <div className="info-label">Попытки</div>
                            </div>
                        </div>

                    </div>

                    {/* Ряд 2 */}
                    <div className="info-row">

                        <div className={`info-card wide ${available ? '' : 'info-card-red'}`}>
                            <CalendarDays
                                size={18}
                                className={`info-icon ${available ? 'blue' : 'red'}`}
                            />
                            <div className="info-text">
                                <div className="info-value">
                                    {formatDate(test.available_from)} - {formatDate(test.available_until)}
                                </div>
                                {!available && (
                                    <div className="info-label red">Недоступен</div>
                                )}
                            </div>
                        </div>

                        {/* ★★★ КАРТОЧКА РЕЗУЛЬТАТА — перемещена сюда ★★★ */}
                        <div className="info-card small">
                            <BadgeCheck size={18} className="info-icon green" />
                            <div className="info-text">
                                <div className="info-value">
                                    {test.resulting_attempt === 'last' ? 'Последний' : 'Лучший'}
                                </div>
                                <div className="info-label">Результат</div>
                            </div>
                        </div>

                        <div className="info-card small">
                            <Eye size={18} className="info-icon blue" />
                            <div className="info-text">
                                <div className="info-value">{viewModeText}</div>
                                <div className="info-label">Вид результата</div>
                            </div>
                        </div>

                    </div>


                </div>

                {/* Правая колонка: описание */}
                <div className="test-description-column">
                    <div className="test-block">
                        <h3>Описание</h3>
                        <div className="test-description">
                            {test.description || <i>Описание отсутствует</i>}
                        </div>
                    </div>
                </div>
            </div>

            {selectedAuthor && (
                <TeacherViewPanel
                    item={selectedAuthor}
                    readOnly
                    onClose={() => setSelectedAuthor(null)}
                />
            )}
        </div>
    );
}
