import { useEffect, useState } from 'react';
import { ChevronLeft } from 'lucide-react';
import {
    useParams,
    useNavigate,
    useLocation,
    useSearchParams,
    Link
} from 'react-router-dom';

import { useAuth } from '../context/auth';
import { useAccess } from '../context/access';

import { getTestById, deleteTest } from '../api/tests';
import { getCourseById } from '../api/courses';
import { getUserById } from '../api/users';
import { getStudentTestAttempts } from '../api/students';
import { getStudentResults } from '../api/results';

import { TestEditPanel, TestInfo, TestResults } from '../panels/testPanels';
import { TestQuestions } from '../panels/questionPanels';
import { StudentTestStatusPanel, StudentAttemptsPanel } from '../panels/studentPanels';

import ErrorMessage from '../components/errorMessage';

import '../pages-styles/testPage.css';
import '../pages-styles/adminPage.css';

export default function TestPage() {
    const { course_id, test_id } = useParams();
    const { user } = useAuth();
    const { roles, userRoleIs } = useAccess();

    const navigate = useNavigate();
    const location = useLocation();
    const [searchParams] = useSearchParams();

    const activeTab = searchParams.get('tab') || 'test';

    const [test, setTest] = useState(null);
    const [course, setCourse] = useState(null);
    const [author, setAuthor] = useState(null);

    const [attemptsInfo, setAttemptsInfo] = useState(null);
    const [studentResult, setStudentResult] = useState(null);

    const [loading, setLoading] = useState(true);
    const [error, setError] = useState(null);
    const [confirmDelete, setConfirmDelete] = useState(false);

    const [showEditPanel, setShowEditPanel] = useState(false);

    const basePath = `/teacher-page/courses/${course_id}/tests/${test_id}`;

    const isTeacher = roles?.teacher && userRoleIs(roles.teacher);
    const isStudent = roles?.student && userRoleIs(roles.student);

    const isAuthorTeacher = author && user && user.id === author.id;

    const loadData = async () => {
        try {
            const t = await getTestById(test_id);
            setTest(t);

            const c = await getCourseById(t.course_id);
            setCourse(c);

            const a = await getUserById(t.author_id);
            setAuthor(a);

            if (isStudent) {
                const att = await getStudentTestAttempts(test_id, user.id);
                setAttemptsInfo(att);

                try {
                    const res = await getStudentResults(t.course_id, t.id, user.id);
                    setStudentResult(res);
                } catch {
                    setStudentResult(null);
                }
            }

            setError(null);

        } catch {
            setError('Не удалось загрузить данные теста');
        } finally {
            setLoading(false);
        }
    };

    useEffect(() => {
        loadData();
    }, [test_id, location.key]);

    if (loading || !test) return null;

    const handleDelete = async (cascade='no') => {
        try {
            await deleteTest(test.course_id, test.id, cascade);
            navigate(`/teacher-page/courses/${test.course_id}`);
        } catch {
            setError('Ошибка удаления теста');
            setConfirmDelete(true);
        }
    };

    const backRoute = `/teacher-page/courses/${course_id}`;

    return (
        <div className="test-page">

            <div className="test-header-top">

                <button
                    className="test-back-btn"
                    onClick={() => navigate(backRoute)}
                >
                    <ChevronLeft size={32} />
                </button>

                <h1 className="test-title">{test.name}</h1>

                {(isTeacher && isAuthorTeacher && activeTab === 'test') && (
                    <div className="test-header-actions">
                        <button
                            className="test-edit-btn-blue"
                            onClick={() => setShowEditPanel(true)}
                        >
                            Редактировать
                        </button>

                        <button
                            className="test-delete-btn"
                            onClick={() => handleDelete(true)}
                        >
                            Удалить
                        </button>
                    </div>
                )}
            </div>

            <div className="test-tabs">

                <Link
                    to={`${basePath}?tab=test`}
                    className={'admin-tab' + (activeTab === 'test' ? ' active' : '')}
                >
                    Тест
                </Link>

                <div className="admin-tab-separator">•</div>

                {isTeacher && (
                    <>
                        <Link
                            to={`${basePath}?tab=questions`}
                            className={'admin-tab' + (activeTab === 'questions' ? ' active' : '')}
                        >
                            Вопросы
                        </Link>
                        <div className="admin-tab-separator">•</div>
                    </>
                )}

                <Link
                    to={`${basePath}?tab=results`}
                    className={'admin-tab' + (activeTab === 'results' ? ' active' : '')}
                >
                    {isTeacher ? "Результаты" : "Попытки"}
                </Link>
            </div>

            {error && !confirmDelete && (
                <ErrorMessage
                    message={error}
                    onClose={() => setError(null)}
                />
            )}

            {activeTab === 'test' && (
                <>
                    <TestInfo test={test} author={author} course={course} />

                    {user.role_id === roles?.student?.id && (
                        <StudentTestStatusPanel
                            test={test}
                            attemptsInfo={attemptsInfo}
                            result={studentResult}
                            onStart={() => navigate(`/teacher-page/courses/${course_id}/tests/${test_id}/run`)}
                        />
                    )}
                </>
            )}

            {activeTab === 'questions' && isTeacher && (
                <TestQuestions
                    testId={test.id}
                    courseId={test.course_id}
                    testName={test.name}
                    canEdit={isAuthorTeacher}
                />
            )}

            {activeTab === 'results' && (
                <>
                    {activeTab === "results" && (
                        isTeacher ? (
                            <TestResults
                                courseId={course_id}
                                test={test}
                            />
                        ) : (
                            <StudentAttemptsPanel
                                courseId={course_id}
                                testId={test_id}
                                studentId={user.id}
                                test={test}
                            />
                        )
                    )}

                </>
            )}


            {showEditPanel && (
                <TestEditPanel
                    test={test}
                    isEdit
                    onClose={() => setShowEditPanel(false)}
                    courseId={test.course_id}
                    onSaved={() => {
                        setShowEditPanel(false);
                        loadData();
                    }}
                />
            )}

            {confirmDelete && (
                <div className="qdel-overlay">
                    <div className="qdel-panel">
                        <h3 className="qdel-title">Удалить c зависимостями?</h3>
                        <p className="qdel-message">
                            Есть связанные данные. Удалить принудительно?
                        </p>
                        <div className="qdel-actions">
                            <button
                                className="qdel-btn qdel-confirm"
                                onClick={() => handleDelete('yes')}
                            >
                                Да
                            </button>
                            <button
                                className="qdel-btn qdel-cancel"
                                onClick={() => setConfirmDelete(false)}
                            >
                                Нет
                            </button>
                        </div>
                    </div>
                </div>
            )}
        </div>
    );
}
