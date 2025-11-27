import '../components-styles/courseCard.css';

export default function CourseCard({
    course,
    subject,
    author,
    isAuthor,
    onOpenCourse,
    onOpenSubject,
    onOpenAuthor
}) {
    return (
        <div className="course-card" onClick={onOpenCourse}>
            <div className="course-card-header">
                <div className="course-card-title">{course.name}</div>

                {isAuthor && (
                    <span
                        className="course-card-star"
                        title="Ваш курс"
                        onClick={(e) => e.stopPropagation()}
                    >
                        ★
                    </span>
                )}
            </div>

            <div className="course-card-subject">
                Предмет:{' '}
                {subject ? (
                    <span
                        className="link-like"
                        onClick={(e) => {
                            e.stopPropagation();
                            onOpenSubject();
                        }}
                    >
                        {subject.name}
                    </span>
                ) : 'Загрузка...'}
            </div>

            <div className="course-card-info">
                Семестр: <strong>{course.semester_number}</strong>
            </div>

            <div className="course-card-author">
                Автор:{' '}
                {isAuthor ? (
                    <span className="link-like" onClick={(e) => e.stopPropagation()}>
                        Вы
                    </span>
                ) : author ? (
                    <span
                        className="link-like"
                        onClick={(e) => {
                            e.stopPropagation();
                            onOpenAuthor();
                        }}
                    >
                        {author.surname} {author.name} {author.middle_name || ''}
                    </span>
                ) : (
                    'Загрузка...'
                )}
            </div>
        </div>
    );
}
