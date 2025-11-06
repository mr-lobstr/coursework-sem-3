import '../components-styles/errorMessage.css';

export default function ErrorMessage({ message }) {
    if (!message) return null;
    return (
        <div className="error-container">
            {message}
        </div>
    );
}
